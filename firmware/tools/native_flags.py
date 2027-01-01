# For the host tests. TinyGPSPlus brings its own millis() when it is not built for
# Arduino, which clashes with ArduinoFake's. Telling that one file it is on Arduino
# makes it use ArduinoFake's, so a test can also set the clock.
import os

Import("env")  # noqa: F821


def as_arduino(env, node):
    fake = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"), "ArduinoFake", "src")
    return env.Object(
        node,
        CPPDEFINES=list(env.get("CPPDEFINES", [])) + [("ARDUINO", 100)],
        CPPPATH=list(env.get("CPPPATH", [])) + [fake],
    )


env.AddBuildMiddleware(as_arduino, "*TinyGPS++.cpp")  # noqa: F821
