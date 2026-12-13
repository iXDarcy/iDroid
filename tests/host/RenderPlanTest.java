// SPDX-License-Identifier: GPL-3.0-or-later
package dev.idroid.panel;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

public final class RenderPlanTest {
    private static void check(boolean ok) { if (!ok) throw new AssertionError(); }

    private static List<String> args(RenderPlan plan, int pass, float hz) {
        List<String> flags = new ArrayList<>(Arrays.asList("--gpu", "socket", "--gpu-not", "cameracaptured"));
        plan.addOptions(flags, pass, hz);
        return flags;
    }

    public static void main(String[] ignored) {
        check(RenderPlan.isG99Redmi("emerald", "unknown"));
        check(RenderPlan.isG99Redmi("custom", "23117RA68G"));
        check(!RenderPlan.isG99Redmi("garnet", "Redmi Note 13 Pro 5G"));
        RenderPlan auto = new RenderPlan(true, false, true, "bad");
        check(auto.mode == RenderPlan.Mode.AUTO && auto.passes() == 2 && !auto.small(0) && auto.small(1));
        check(new PhoneDisplay(390, auto.defaultScale()).spec().equals("780x1688@2"));
        check(new PhoneDisplay(390, 3).standard());
        check(new PhoneDisplay(390, auto.defaultScale()).effective(Arrays.asList("--phone-display", "1170x2532@3")).scale == 3);
        check(args(auto, 0, 120).contains("60"));
        check(args(auto, 0, 48).contains("48"));
        check(!args(auto, 0, 0).contains("--refresh"));
        check(!RenderPlan.softwareCompositor(args(auto, 0, 120)));
        check(RenderPlan.softwareCompositor(args(auto, 1, 120)));
        check(RenderPlan.softwareCompositor(new ArrayList<String>()));
        check(args(auto, 0, 120).contains("CA_DISABLE_COMPUTE_BLUR=1"));
        RenderPlan glass = new RenderPlan(true, false, true, "GLASS");
        check(glass.passes() == 2 && !glass.appsOnly(0));
        check(!args(glass, 0, 120).contains("CA_DISABLE_COMPUTE_BLUR=1"));
        check(!args(glass, 0, 120).contains("CA_DISABLE_BACKDROP_COMPUTE=1"));
        check(glass.small(1) && !glass.appsOnly(1));
        check(args(glass, 1, 120).contains("CA_DISABLE_COMPUTE_BLUR=1"));
        check(args(glass, 1, 120).contains("CA_DISABLE_BACKDROP_COMPUTE=1"));
        check(!RenderPlan.softwareCompositor(args(glass, 1, 120)));
        RenderPlan apps = new RenderPlan(true, false, true, "APPS");
        check(apps.passes() == 1 && apps.small(0));
        for (int i = 0; i < apps.passes(); i++) {
            check(apps.appsOnly(i) && RenderPlan.softwareCompositor(args(apps, i, 120)));
            check(args(apps, i, 120).contains("CA_DISABLE_BACKDROP_COMPUTE=1"));
        }
        check(new RenderPlan(true, false, true, "CPU").passes() == 0);
        RenderPlan other = new RenderPlan(true, false, false, "AUTO");
        check(other.passes() == 1 && other.defaultScale() == 3 && args(other, 0, 120).contains("120"));
        RenderPlan watch = new RenderPlan(false, true, true, "CPU");
        check(watch.passes() == 2 && !watch.appsOnly(0) && watch.appsOnly(1));
        check(new RenderPlan(false, false, true, "APPS").passes() == 1);
        System.out.println("RenderPlanTest passed");
    }
}
