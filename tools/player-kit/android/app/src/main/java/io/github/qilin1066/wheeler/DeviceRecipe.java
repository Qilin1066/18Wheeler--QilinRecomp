package io.github.qilin1066.wheeler;

import android.content.Context;
import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

final class DeviceRecipe {
    private DeviceRecipe() {}

    static File input(Context context) { return LauncherActivity.discFile(context); }
    static File identityFile(Context context) { return input(context); }
    static List<String> compilerFlags() { return List.of("-fno-fast-math", "-frounding-math"); }

    static void checkDisc(Context context, Path work, File disc) throws IOException, InterruptedException {
        DeviceBuild.run(context, work, "Disc check", List.of(DeviceBuild.tool(context, "qilin_lift").getPath(),
            "identify", disc.getPath(), "--json", "--build", "18 Wheeler: American Pro Trucker (Europe)"));
    }

    static void generate(Context context, File disc, Path kit, Path stage, Path output)
            throws IOException, InterruptedException {
        Path extract = Files.createDirectory(stage.resolve("disc"));
        String qilin = DeviceBuild.tool(context, "qilin_lift").getPath();
        // --program, as the desktop launcher's step (tools/game.conf): a reissue whose IP.BIN names
        // a renamed, byte-identical copy of the boot file is staged as 1ST_READ.BIN; --file asked
        // for that name alone and stopped on such a disc.
        DeviceBuild.runAgain(context, stage, "Disc extraction", List.of(qilin,
            "extract", disc.getPath(), "--program", "1ST_READ.BIN", "--out", extract.toString()), extract);
        String program = extract.resolve("1ST_READ.BIN").toString();
        // --unchecked, as the desktop launcher's steps (tools/game.conf): another release, which the
        // disc check takes as unchecked; the known build ignores it.
        DeviceBuild.runAgain(context, stage, "Game recompiler", List.of(qilin, "lift", program, "--out", output.toString(), "--unchecked"), output);
        DeviceBuild.runAgain(context, stage, "Audio recompiler", List.of(qilin, "armlift", program, "--out", output.toString(), "--unchecked"), null);
    }
}
