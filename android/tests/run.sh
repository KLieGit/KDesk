#!/bin/sh
# Fast tests of the KDesk logic. Needs only a JDK (JAVA_HOME, PATH or Android Studio's).
set -e
cd "$(dirname "$0")/.."
JBR="/c/Program Files/Android/Android Studio/jbr"
if [ -n "$JAVA_HOME" ]; then BIN="$JAVA_HOME/bin/"
elif command -v javac >/dev/null 2>&1; then BIN=""
else BIN="$JBR/bin/"
fi
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
"${BIN}javac" -encoding UTF-8 -d "$OUT" app/src/main/java/com/limelight/kdesk/Keys.java app/src/main/java/com/limelight/kdesk/RadialModel.java app/src/main/java/com/limelight/kdesk/Launch.java app/src/main/java/com/limelight/kdesk/Zoom.java app/src/main/java/com/limelight/kdesk/TapDrag.java tests/KDeskTest.java
"${BIN}java" -cp "$OUT" KDeskTest
