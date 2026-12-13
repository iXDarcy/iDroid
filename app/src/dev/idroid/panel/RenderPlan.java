// SPDX-License-Identifier: GPL-3.0-or-later
package dev.idroid.panel;

import java.util.Collections;
import java.util.List;
import java.util.Locale;

/** One decision shared by setup, boot and the display settings. No Android dependencies. */
final class RenderPlan {
    enum Mode { AUTO, GLASS, APPS, CPU }
    static final String PREF = "phone_renderer";
    final boolean redmi, watch;
    final Mode mode;

    static boolean isG99Redmi(String device, String model) {
        String code = device.toLowerCase(Locale.ROOT);
        String name = model.trim().toLowerCase(Locale.ROOT);
        // Avoid matching the 5G model (garnet) or every MediaTek device.
        return code.equals("emerald") || code.startsWith("emerald_")
                || name.equals("23117ra68g") || name.equals("23117ra68l")
                || name.equals("redmi note 13 pro 4g");
    }

    RenderPlan(boolean phone, boolean watch, boolean redmi, String saved) {
        this.redmi = phone && redmi;
        this.watch = watch;
        Mode selected = Mode.AUTO;
        if (phone) for (Mode m : Mode.values()) if (m.name().equals(saved)) selected = m;
        mode = selected;
    }

    int defaultScale() { return redmi ? 2 : 3; }

    // The G57 reports 512, not 1024. Auto can retry at the existing small
    // floor, but keeps the compositor on CPU there. Only an explicit GLASS
    // request on emerald may try GPU composition with render-pass blur at 512.
    int passes() {
        if (mode == Mode.CPU) return 0;
        if (redmi && mode == Mode.APPS) return 1;  // direct 512 test
        return watch || redmi || mode == Mode.APPS ? 2 : 1;
    }

    boolean small(int pass) { return pass == 1 || (redmi && mode == Mode.APPS); }
    boolean appsOnly(int pass) { return mode == Mode.APPS || (small(pass) && mode != Mode.GLASS); }

    void addOptions(List<String> args, int pass, float allowed) {
        if (appsOnly(pass)) Collections.addAll(args, "--gpu-not", "backboardd");
        // Default: CA renders blur with render passes. GLASS explicitly tries
        // the system's native backdrop kernels, only after the full GPU check.
        if (mode != Mode.GLASS || small(pass)) Collections.addAll(args,
                "--guest-env", "CA_DISABLE_COMPUTE_BLUR=1",
                "--guest-env", "CA_DISABLE_BACKDROP_COMPUTE=1");
        if (redmi || mode == Mode.APPS) allowed = Math.min(allowed, 60f);
        if (allowed >= 10) Collections.addAll(args, "--refresh", String.valueOf(Math.round(allowed)));
    }

    static boolean softwareCompositor(List<String> args) {
        if (args.isEmpty()) return true;
        for (int i = 0; i + 1 < args.size(); i += 2)
            if ("--gpu-not".equals(args.get(i)) && "backboardd".equals(args.get(i + 1))) return true;
        return false;
    }
}
