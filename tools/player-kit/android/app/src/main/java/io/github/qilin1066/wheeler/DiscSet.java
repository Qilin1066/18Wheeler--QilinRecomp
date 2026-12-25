package io.github.qilin1066.wheeler;

import android.content.ContentResolver;
import android.content.Context;
import android.net.Uri;
import android.provider.DocumentsContract;
import java.io.BufferedReader;
import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.StringReader;
import java.nio.ByteBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.Charset;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardOpenOption;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.function.LongConsumer;
import java.util.function.ToLongFunction;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

// A disc image the player chose: one CHD file, or a folder holding one GDI or CUE sheet with its
// track files, which are copied and nothing else in the folder.
final class DiscSet {
    private DiscSet() {}

    static final String[] SHEETS = { ".gdi", ".cue", ".chd" };
    private static final int MAX_SHEET_BYTES = 1024 * 1024;
    private static final Pattern CUE_FILE = Pattern.compile("^\\s*FILE\\s+(?:\"([^\"]+)\"|([^\"]+?))\\s+(?:\"[^\"\\s]+\"|[^\"\\s]+)\\s*$", Pattern.CASE_INSENSITIVE);
    private static final Pattern GDI_TRACK = Pattern.compile("^\\s*\\d+\\s+\\d+\\s+\\d+\\s+\\d+\\s+(?:\"([^\"]+)\"|([^\"]+?))\\s+\\d+\\s*$");

    static boolean isImage(String name) {
        String lower = name.toLowerCase(Locale.ROOT);
        for (String extension : SHEETS) if (lower.endsWith(extension)) return true;
        return false;
    }

    // A CHD file's first eight bytes ("MComprHD", MAME's compressed hunks of data).
    static boolean isChd(byte[] head) {
        return head.length >= 8 && new String(head, 0, 8, StandardCharsets.US_ASCII).equals("MComprHD");
    }

    // The disc in an imported folder: its one .gdi, .cue or .chd.
    static File image(File folder) {
        File[] files = folder.listFiles();
        if (files == null) return new File(folder, "missing");
        for (String extension : SHEETS)
            for (File file : files)
                if (file.isFile() && file.getName().toLowerCase(Locale.ROOT).endsWith(extension)) return file;
        return new File(folder, "missing");
    }

    // The track files a GDI or CUE sheet names.
    static List<String> tracks(InputStream sheet, boolean gdi) throws IOException {
        return tracks(readSheet(sheet, "disc sheet", -1), gdi);
    }

    private static List<String> tracks(String sheet, boolean gdi) throws IOException {
        Set<String> names = new LinkedHashSet<>();
        Pattern pattern = gdi ? GDI_TRACK : CUE_FILE;
        BufferedReader reader = new BufferedReader(new StringReader(sheet));
        boolean trackCount = gdi;
        for (String line; (line = reader.readLine()) != null;) {
            if (line.isBlank()) continue;
            if (trackCount) { trackCount = false; continue; }
            Matcher m = pattern.matcher(line);
            if (!m.find()) continue;
            names.add(trackPath(m.group(1) != null ? m.group(1) : m.group(2)));
        }
        if (names.isEmpty()) throw new IOException("The disc sheet names no track files.");
        return new ArrayList<>(names);
    }

    // Use the copied files' exact spelling. The provider's Unicode case matching can find names
    // that the native reader's ASCII fallback cannot open on Android's case-sensitive filesystem.
    static String rewriteTracks(String sheet, boolean gdi, Map<String, String> paths) throws IOException {
        Pattern pattern = gdi ? GDI_TRACK : CUE_FILE;
        String[] lines = sheet.split("\\r\\n|\\r|\\n", -1);
        for (int i = 0; i < lines.length; ++i) {
            Matcher match = pattern.matcher(lines[i]);
            if (!match.matches()) continue;
            int group = match.group(1) != null ? 1 : 2;
            String actual = paths.get(trackPath(match.group(group)));
            if (actual != null) lines[i] = lines[i].substring(0, match.start(group)) + actual + lines[i].substring(match.end(group));
        }
        return String.join("\n", lines);
    }

    // Match the native disc reader's size limit and accept the same Unicode byte order marks.
    private static String readSheet(InputStream sheet, String name, long expected) throws IOException {
        byte[] bytes = sheet.readNBytes(MAX_SHEET_BYTES + 1);
        if (bytes.length > MAX_SHEET_BYTES) throw new IOException("The disc sheet is too large.");
        requireCompleteCopy(name, expected, bytes.length);
        Charset encoding = StandardCharsets.UTF_8;
        if (bytes.length >= 2) {
            int prefix = (Byte.toUnsignedInt(bytes[0]) << 8) | Byte.toUnsignedInt(bytes[1]);
            if (prefix == 0xfffe || prefix == 0xfeff) encoding = StandardCharsets.UTF_16;
        }
        String text;
        try {
            text = encoding.newDecoder().decode(ByteBuffer.wrap(bytes)).toString();
        } catch (CharacterCodingException error) {
            throw new IOException("The disc sheet contains invalid " + encoding.name() + " text.", error);
        }
        if (text.indexOf('\0') >= 0) throw new IOException("The disc sheet contains a NUL character.");
        return text.startsWith("\uFEFF") ? text.substring(1) : text;
    }

    // The Android picker grants the chosen tree. Accept its own subdirectories and the separators
    // used by sheets written on Windows, but keep every source and destination inside that tree.
    private static String trackPath(String name) throws IOException {
        String portable = name.replace('\\', '/');
        if (portable.startsWith("/") || portable.matches("^[A-Za-z]:.*"))
            throw new IOException("The disc sheet names a track outside its folder: " + name);
        List<String> components = new ArrayList<>();
        for (String component : portable.split("/", -1)) {
            if (component.equals(".")) continue;
            if (component.isEmpty() || component.equals(".."))
                throw new IOException("The disc sheet names an invalid track path: " + name);
            components.add(component);
        }
        if (components.isEmpty() || portable.endsWith("/."))
            throw new IOException("The disc sheet names a directory as a track: " + name);
        return String.join("/", components);
    }

    // Room for `bytes` more in `folder`, with some to spare, or an error that says how much is needed.
    static void requireSpace(File folder, long bytes) throws IOException {
        requireSpace(folder, bytes, File::getUsableSpace);
    }
    // `room`: how much is free where a folder is (DeviceBuild.freeSpace).
    static void requireSpace(File folder, long bytes, ToLongFunction<File> room) throws IOException {
        if (bytes <= 0) return;
        File existing = folder;
        while (existing != null && !existing.exists()) existing = existing.getParentFile();
        if (existing == null) return;
        long free = room.applyAsLong(existing), spare = 64L << 20;
        if (free > 0 && free < bytes + spare)
            throw new IOException("There isn't room for the disc on this device: it needs about " + megabytes(bytes + spare)
                + " MB, and " + megabytes(free) + " MB is free. Free some space, then try again.");
    }

    private static long megabytes(long bytes) { return (bytes + (1L << 20) - 1) >> 20; }

    static void requireCompleteCopy(String name, long expected, long copied) throws IOException {
        if (expected >= 0 && copied != expected)
            throw new IOException("The disc file " + name + " was incomplete or changed. Expected " + expected
                + " bytes and read " + copied + ". Make the file available offline, then import it again.");
    }

    // The one entry of that name (exactly, or else without regard to case, as gdrom.cpp opens a
    // track); null if there's none; an error if more than one would do.
    static DocumentTree.Entry named(List<DocumentTree.Entry> files, String name) throws IOException {
        DocumentTree.Entry exact = null, folded = null;
        int exacts = 0, foldeds = 0;
        for (DocumentTree.Entry entry : files) {
            if (entry.name.equals(name)) { exact = entry; ++exacts; }
            else if (entry.name.equalsIgnoreCase(name)) { folded = entry; ++foldeds; }
        }
        if (exacts > 1 || exacts == 0 && foldeds > 1)
            throw new IOException("The folder has more than one file named " + name + ". Choose a folder with only this game's files.");
        return exact != null ? exact : folded;
    }

    // Copies the folder's disc into target (a new directory) and returns the bytes copied.
    static long copyFolder(Context context, Uri tree, File target, LongConsumer progress) throws IOException {
        ContentResolver resolver = context.getContentResolver();
        String root = DocumentsContract.getTreeDocumentId(tree);
        // Leniently: only the disc's own files must be there once and copyable by name; anything
        // else in the folder (a cloud drive's duplicates, a name with a slash) is left alone.
        List<DocumentTree.Entry> files = DocumentTree.children(resolver, tree, root, false, true);
        List<DocumentTree.Entry> sheets = new ArrayList<>();
        for (DocumentTree.Entry entry : files)
            if (!entry.folder && !entry.name.startsWith(".") && isImage(entry.name)) sheets.add(entry);
        if (sheets.isEmpty())
            throw new IOException("The folder has no .gdi, .cue or .chd disc image.");
        if (sheets.size() > 1)
            throw new IOException("The folder has more than one disc image. Choose a folder with only this game's files.");
        DocumentTree.Entry sheet = sheets.get(0);
        Map<String, DocumentTree.Entry> copy = new LinkedHashMap<>();
        copy.put(sheet.name, sheet);
        String name = sheet.name.toLowerCase(Locale.ROOT);
        byte[] sheetData = null;
        if (!name.endsWith(".chd")) {
            String text;
            try (InputStream in = open(resolver, tree, sheet)) {
                text = readSheet(in, sheet.name, sheet.size);
            }
            boolean gdi = name.endsWith(".gdi");
            Map<String, String> replacements = new LinkedHashMap<>();
            for (String track : tracks(text, gdi)) {
                String actual = addTrack(resolver, tree, files, sheet.name, track, copy);
                if (!track.equals(actual)) replacements.put(track, actual);
            }
            if (!replacements.isEmpty()) text = rewriteTracks(text, gdi, replacements);
            sheetData = text.getBytes(StandardCharsets.UTF_8);
            if (sheetData.length > MAX_SHEET_BYTES) throw new IOException("The disc sheet is too large when saved as UTF-8.");
        }
        long total = 0;
        for (DocumentTree.Entry entry : copy.values())
            total += entry == sheet && sheetData != null ? sheetData.length : Math.max(entry.size, 0);
        requireSpace(target, total, folder -> DeviceBuild.freeSpace(context, folder));
        DeviceBuild.makeRoom(context, target.getAbsoluteFile().getParentFile(), total);
        Files.createDirectory(target.toPath());
        byte[] buffer = new byte[1024 * 1024];
        long copied = 0;
        for (Map.Entry<String, DocumentTree.Entry> track : copy.entrySet()) {
            DocumentTree.Entry entry = track.getValue();
            File destination = new File(target, track.getKey());
            Files.createDirectories(destination.getParentFile().toPath());
            boolean rewritten = entry == sheet && sheetData != null;
            long start = copied;
            try (InputStream in = rewritten ? new ByteArrayInputStream(sheetData) : open(resolver, tree, entry);
                 OutputStream out = Files.newOutputStream(destination.toPath(),
                     StandardOpenOption.CREATE_NEW, StandardOpenOption.WRITE)) {
                for (int n; (n = in.read(buffer)) != -1;) {
                    if (Thread.interrupted()) throw new java.io.InterruptedIOException("Stopped.");
                    out.write(buffer, 0, n);
                    long before = copied / (8 << 20);
                    copied += n;
                    if (copied / (8 << 20) != before) progress.accept(copied);
                }
            }
            if (!rewritten) requireCompleteCopy(track.getKey(), entry.size, copied - start);
        }
        return copied;
    }

    private static String addTrack(ContentResolver resolver, Uri tree, List<DocumentTree.Entry> root,
                                   String sheet, String track, Map<String, DocumentTree.Entry> copy) throws IOException {
        String[] components = track.split("/");
        List<String> actual = new ArrayList<>();
        List<DocumentTree.Entry> entries = root;
        for (int i = 0; i < components.length; ++i) {
            boolean directory = i + 1 < components.length;
            DocumentTree.Entry entry = named(entries, components[i]);
            if (entry == null || entry.folder != directory)
                throw new IOException(sheet + " needs " + track + ", which isn't in the folder.");
            actual.add(entry.name);
            if (directory) entries = DocumentTree.children(resolver, tree, entry.id, false, true);
            else copy.putIfAbsent(String.join("/", actual), entry);
        }
        return String.join("/", actual);
    }

    private static InputStream open(ContentResolver resolver, Uri tree, DocumentTree.Entry entry) throws IOException {
        InputStream in = resolver.openInputStream(DocumentsContract.buildDocumentUriUsingTree(tree, entry.id));
        if (in == null) throw new IOException("Cannot open " + entry.name + ".");
        return in;
    }
}
