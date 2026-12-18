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
}
