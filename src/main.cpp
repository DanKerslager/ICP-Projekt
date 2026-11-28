#include <cstdlib>
#include <iostream>
#include <string>

#include "App.h"
#include "tracking/TrackingViewer.h"

int main(int argc, char** argv)
{
    // icp                  -> live tracking view from camera 0
    // icp --track [video]  -> live tracking view (no video = camera)
    // icp --bench video    -> same, but video read as fast as possible: max FPS and cost per stage
    // icp --app            -> OpenGL window
    std::string mode = argc >= 2 ? argv[1] : "";
    std::string path = argc >= 3 ? argv[2] : "";
    if (mode.empty() || mode == "--track")
        return run_tracking_viewer(path);
    if (mode == "--bench")
        return run_tracking_viewer(path, false);
    if (mode != "--app") {
        std::cerr << "Unknown mode '" << mode << "'. Use: icp [--track [video] | --bench video | --app]\n";
        return EXIT_FAILURE;
    }

    try {
        App app;
        app.init();
        return app.run();
    }
    catch (const std::exception& e) {
        std::cerr << "App failed: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
}
