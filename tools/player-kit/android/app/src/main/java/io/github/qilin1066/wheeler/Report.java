package io.github.qilin1066.wheeler;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.List;

// The words of the launcher's messages (LauncherActivity): plain Java, checked by
// tools/player-kit/android/check-java.sh without a device.
final class Report {
    private Report() {}

    // What went wrong, in words: the message, not the exception's class ("IOException: ..."),
    // and the class's own name only when there's no message at all.
    static String describe(Throwable e) {
        if (LostSource.is(e)) return LostSource.TEXT;
        String text = e.getMessage();
        return text != null && !text.isBlank() ? text : e.getClass().getSimpleName();
    }
    // The last lines of a log (the failed step's own error), for a message; empty if there are none.
    static String lastLines(File file, int count) {
        try {
            // (Decoded leniently: a compiler's message with a stray byte would fail a strict read.)
            String[] lines = new String(Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8).split("\r?\n");
            List<String> kept = new ArrayList<>();
            for (int i = lines.length - 1; i >= 0 && kept.size() < count; --i)
                if (!lines[i].isBlank()) kept.add(0, lines[i]);
            return kept.isEmpty() ? "" : "\n\nThe build log ends:\n" + String.join("\n", kept);
        } catch (IOException | RuntimeException e) {
            return "";
        }
    }

    // What `qilin identify --json` said of a disc it refused (its last answer in the log's text):
    // the words the desktop launcher shows ("This disc isn't a version this download knows..."),
    // or null if there's no answer there.
    static String identifyMessage(String log) {
        String[] lines = log.split("\\r?\\n");
        for (int i = lines.length - 1; i >= 0; --i) {
            String line = lines[i].trim();
            if (!line.startsWith("{\"ok\":")) continue;
            int at = line.indexOf("\"message\": \"");
            if (at < 0) return null;
            StringBuilder text = new StringBuilder();
            for (int k = at + 12; k < line.length(); ++k) {
                char c = line.charAt(k);
                if (c == '"') return text.length() > 0 ? text.toString() : null;
                if (c != '\\' || k + 1 >= line.length()) { text.append(c); continue; }
                char e = line.charAt(++k);
                if (e == 'u' && k + 4 < line.length()) {
                    try {
                        text.append((char) Integer.parseInt(line.substring(k + 1, k + 5), 16));
                    } catch (NumberFormatException bad) {
                        return null;
                    }
                    k += 4;
                } else text.append(e == 'n' ? '\n' : e == 't' ? '\t' : e == 'r' ? '\r' : e);
            }
            return null;
        }
        return null;
    }
}
