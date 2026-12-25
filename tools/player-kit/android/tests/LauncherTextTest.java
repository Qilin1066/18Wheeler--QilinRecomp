package io.github.qilin1066.wheeler;

// The APK launcher's plain-Java parts, without a device (check-java.sh): the track files a disc
// sheet names (DiscSet.tracks), which file in the chosen folder is a track (DiscSet.named), the
// free-space check (DiscSet.requireSpace), how many files are compiled at once
// (DeviceBuild.compileWorkers) and the words of its messages (Report).
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
public final class LauncherTextTest {
    static int failures;
    static void check(boolean ok, String what) { if (!ok) { System.out.println("FAIL " + what); ++failures; } }
    static List<String> tracks(String text, boolean gdi) throws IOException {
        return DiscSet.tracks(new ByteArrayInputStream(text.getBytes(StandardCharsets.UTF_8)), gdi);
    }
    public static void main(String[] a) throws Exception {
        String cue = "FILE \"Game (Track 1).bin\" BINARY\r\n  TRACK 01 MODE1/2352\r\nFILE \"Game (Track 2).bin\" BINARY\r\n";
        check(tracks(cue, false).equals(List.of("Game (Track 1).bin", "Game (Track 2).bin")), "plain cue");
        check(tracks("\uFEFF" + cue, false).equals(List.of("Game (Track 1).bin", "Game (Track 2).bin")), "cue with BOM keeps track 1: " + tracks("\uFEFF" + cue, false));
        String gdi = "3\n1 0 4 2352 track01.bin 0\n2 600 0 2352 \"track 02.raw\" 0\n3 45000 4 2352 track03.bin 0\n";
        check(tracks(gdi, true).equals(List.of("track01.bin", "track 02.raw", "track03.bin")), "gdi");
        check(tracks("\uFEFF" + gdi, true).equals(List.of("track01.bin", "track 02.raw", "track03.bin")), "gdi with BOM");
        String unicodeCue = "\uFEFFFILE \"Piste \u00e9t\u00e9.bin\" BINARY\r\n";
        check(DiscSet.tracks(new ByteArrayInputStream(unicodeCue.getBytes(StandardCharsets.UTF_16LE)), false)
            .equals(List.of("Piste \u00e9t\u00e9.bin")), "UTF-16 little-endian CUE keeps the track name");
        check(DiscSet.tracks(new ByteArrayInputStream(("\uFEFF" + gdi).getBytes(StandardCharsets.UTF_16BE)), true)
            .equals(List.of("track01.bin", "track 02.raw", "track03.bin")), "UTF-16 big-endian GDI keeps all tracks");
        try {
            DiscSet.tracks(new ByteArrayInputStream(new byte[] {(byte) 0xff, (byte) 0xfe, 'F'}), false);
            check(false, "refuse truncated UTF-16");
        } catch (IOException e) {
            check(e.getMessage().contains("UTF-16"), "truncation identifies the encoding");
        }
        check(tracks("FILE .\\Tracks\\Data Track.bin BINARY\n", false).equals(List.of("Tracks/Data Track.bin")),
            "cue: relative Windows track path with unquoted spaces");
        check(tracks("1\n1 45000 4 2352 tracks/track 03.bin 0\n", true).equals(List.of("tracks/track 03.bin")),
            "gdi: relative track path with unquoted spaces");
        String hiddenCue = "FILE \".tracks/PISTE ÉTÉ.BIN\" BINARY\r\n  TRACK 01 MODE1/2352\r\n";
        check(DiscSet.rewriteTracks(hiddenCue, false, Map.of(".tracks/PISTE ÉTÉ.BIN", ".tracks/Piste été.bin"))
            .equals("FILE \".tracks/Piste été.bin\" BINARY\n  TRACK 01 MODE1/2352\n"),
            "copied CUE uses the provider's exact Unicode spelling inside hidden subdirectories");
        check(DiscSet.rewriteTracks(gdi, true, Map.of("track 02.raw", "TRACK 02.RAW"))
            .equals(gdi.replace("track 02.raw", "TRACK 02.RAW")), "rewriting GDI names preserves sector sizes and offsets");
        for (String path : List.of("../track.bin", "tracks/../track.bin", "/track.bin", "C:\\track.bin")) {
            try {
                tracks("FILE \"" + path + "\" BINARY\n", false);
                check(false, "refuse track path outside the chosen tree: " + path);
            } catch (IOException e) {
                check(e.getMessage().contains(path), "refusal names the track: " + path);
            }
        }
        DocumentTree.Entry x = new DocumentTree.Entry("1", "Track01.bin", false, 10), y = new DocumentTree.Entry("2", "track01.bin", false, 10),
            z = new DocumentTree.Entry("3", "notes.txt", false, 1), z2 = new DocumentTree.Entry("4", "notes.txt", false, 1);
        check(DiscSet.named(List.of(x, z, z2), "Track01.bin") == x, "exact");
        check(DiscSet.named(List.of(x, z, z2), "TRACK01.BIN") == x, "folded");
        check(DiscSet.named(List.of(x, y), "Track01.bin") == x, "exact wins over a fold");
        check(DiscSet.named(List.of(z), "missing.bin") == null, "missing");
        try { DiscSet.named(List.of(x, y), "TRACK01.BIN"); check(false, "ambiguous fold refused"); } catch (IOException e) { System.out.println("refused: " + e.getMessage()); }
        try { DiscSet.named(List.of(z, z2), "notes.txt"); check(false, "duplicate refused"); } catch (IOException e) { System.out.println("refused: " + e.getMessage()); }
        File here = new File(System.getProperty("java.io.tmpdir")).getAbsoluteFile();
        DiscSet.requireSpace(new File(here, "not/yet/made"), 1 << 20);
        try { DiscSet.requireSpace(here, Long.MAX_VALUE / 4); check(false, "space refused"); } catch (IOException e) { System.out.println("refused: " + e.getMessage()); }
        check(Report.describe(new IOException("The folder has no disc.")).equals("The folder has no disc."), "describe message");
        check(Report.describe(new NullPointerException()).equals("NullPointerException"), "describe no message");
        check(DiscSet.isChd("MComprHD\0\0\0\u007c".getBytes(StandardCharsets.ISO_8859_1)), "chd header");
        check(!DiscSet.isChd("FILE \"a".getBytes(StandardCharsets.ISO_8859_1)), "a cue isn't a chd");
        check(!DiscSet.isChd(new byte[3]), "a short file isn't a chd");
        DiscSet.requireCompleteCopy("unknown-size.chd", -1, 8192);
        DiscSet.requireCompleteCopy("complete.bin", 4704, 4704);
        for (long bytesRead : List.of(2352L, 7056L)) {
            try {
                DiscSet.requireCompleteCopy("Track 3.bin", 4704, bytesRead);
                check(false, "refuse incomplete or changed track");
            } catch (IOException e) {
                check(e.getMessage().contains("Track 3.bin") && e.getMessage().contains("4704")
                    && e.getMessage().contains(Long.toString(bytesRead)), "copy failure identifies the track and byte counts");
            }
        }
        String identify = "Disc check\n{\"ok\": false, \"title\": \"\", \"id\": \"\", \"version\": \"\", \"message\": "
            + "\"Can't read \\\"x.chd\\\": it\\u2019s not a CHD.\", \"checked\": true}\n";
        check("Can't read \"x.chd\": it\u2019s not a CHD.".equals(Report.identifyMessage(identify)), "identify message: " + Report.identifyMessage(identify));
        check(Report.identifyMessage("Disc check\nno answer\n") == null, "no identify answer");
        check(Report.identifyMessage("{\"ok\": false, \"message\": \"cut") == null, "a cut answer");
        final long gb = 1L << 30;
        check(DeviceBuild.compileWorkers(8 * gb, gb / 2, 8, 40) == 4, "8 cores, 8 GB free: four at once");
        check(DeviceBuild.compileWorkers(3 * gb, gb / 2, 8, 40) == 1, "little memory: one");
        check(DeviceBuild.compileWorkers(4 * gb, gb / 2, 8, 40) == 2, "some memory: two");
        check(DeviceBuild.compileWorkers(16 * gb, gb / 2, 2, 40) == 1, "two cores: one");
        check(DeviceBuild.compileWorkers(0, 0, 8, 40) == 1, "nothing known: one");
        check(DeviceBuild.compileWorkers(16 * gb, gb / 2, 8, 2) == 2, "two files: two");
        check(DeviceBuild.killed(137) && !DeviceBuild.killed(1) && !DeviceBuild.killed(0), "a compiler ended by a signal is told from one that failed");
        File log = File.createTempFile("build", ".log");
        try (Writer w = new FileWriter(log, StandardCharsets.UTF_8)) { for (int i = 1; i <= 20; ++i) w.write("line " + i + "\n\n"); }
        String tail = Report.lastLines(log, 3);
        check(tail.endsWith("line 18\nline 19\nline 20") && tail.contains("The build log ends:"), "last lines: " + tail);
        check(Report.lastLines(new File(log.getPath() + ".none"), 3).isEmpty(), "no log");
        log.delete();
        System.out.println(failures == 0 ? "ALL OK" : failures + " FAILED");
        System.exit(failures == 0 ? 0 : 1);
    }
}
