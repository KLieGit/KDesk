package com.limelight.kdesk;

/** What tapping an app card does. Plain Java so it can be tested without Android. */
public class Launch {
    /**
     * @param runningId app currently running on the PC, 0 if none
     * @return the id of the app to stream straight away, or 0 to ask first
     */
    public static int direct(int tappedId, String tappedName, int runningId) {
        if (runningId == 0 || runningId == tappedId) {
            return tappedId;
        }
        // "Desktop" is just the PC screen: rejoin the session as it is instead of closing what runs
        return "Bureau".equalsIgnoreCase(tappedName) || "Desktop".equalsIgnoreCase(tappedName) ? runningId : 0;
    }
}
