// Peanuts Native ARM: the Android app's mod ports (dev.peanuts.mods.ModPort / PortInstall, plain Java) run on Linux: a mod added as it came (its romfs/ and exefs/ in
// its folder) becomes what an install of it with the port holds, in place. The game's own files the port needs are read from the game's .nup by pn_mods.py's helper.
//   java -cp <classes> dev.peanuts.mods.PnPort <mod folder> <title ID> <port .tsv> <python> <pn_mods.py> <game folder>
package dev.peanuts.mods;



import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;

public final class PnPort {
    public static void main(String[] a) throws Exception {
        if (a.length != 6) { System.err.println("usage: PnPort <mod folder> <title ID> <port .tsv> <python> <pn_mods.py> <game folder>"); System.exit(2); }
        File mod = new File(a[0]);
        String text = new String(Files.readAllBytes(new File(a[2]).toPath()), StandardCharsets.UTF_8);
        ModPort port = ModPort.parse(new File(a[2]).getName(), text);
        String py = a[3], tool = a[4], game = a[5];
        ModPort.GameFiles files = path -> {
            Process p = new ProcessBuilder(py, tool, "gamefile", game, path).redirectError(ProcessBuilder.Redirect.INHERIT).start();
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            try (InputStream in = p.getInputStream()) { in.transferTo(out); }
            int rc;
            try { rc = p.waitFor(); } catch (InterruptedException e) { throw new IOException(e); }
            if (rc != 0) return null;   // a file the game does not have: the port skips it (ModPort.copy)
            return out.toByteArray();
        };
        System.out.println("port: " + port.id() + " on " + mod);
        PortInstall.convert(mod, a[1], port, files, () -> false);
        System.out.println("port: done");
    }
}
