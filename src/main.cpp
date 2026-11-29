#include <cstdlib>
#include <iostream>
#include <string>

#include "App.h"
#include "tracking/TrackingViewer.h"

int main(int argc, char** argv)
{
    // icp                  -> game window with camera 0
    // icp --app [video]    -> game window (no video = camera)
    // icp --track [video]  -> OpenCV debug view of tracking
    // icp --bench video    -> same, but video read as fast as possible: max FPS and cost per stage
    std::string mode = argc >= 2 ? argv[1] : "";
    std::string path = argc >= 3 ? argv[2] : "";
    if (mode == "--track")
        return run_tracking_viewer(path);
    if (mode == "--bench")
        return run_tracking_viewer(path, false);
    if (!mode.empty() && mode != "--app") {
        std::cerr << "Unknown mode '" << mode << "'. Use: icp [--app [video] | --track [video] | --bench video]\n";
        return EXIT_FAILURE;
    }

    try {
        App app;
        app.init(path);
        return app.run();
    }
    catch (const std::exception& e) {
        std::cerr << "App failed: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
}
