package com.limelight.kdesk;

/** What tapping an app card does. Plain Java so it can be tested without Android. */
public class Launch {
    /** The app that is just the PC screen (Sunshine names it "Desktop", or "Bureau" in French) */
    public static boolean isDesktop(String name) {
        return "Bureau".equalsIgnoreCase(name) || "Desktop".equalsIgnoreCase(name);
    }

    /**
     * @param runningId app currently running on the PC, 0 if none
     * @return the id of the app to stream straight away, or 0 to ask first
     */
    public static int direct(int tappedId, String tappedName, int runningId) {
        if (runningId == 0 || runningId == tappedId) {
            return tappedId;
        }
        // "Desktop" is just the PC screen: rejoin the session as it is instead of closing what runs
        return isDesktop(tappedName) ? runningId : 0;
    }
}
