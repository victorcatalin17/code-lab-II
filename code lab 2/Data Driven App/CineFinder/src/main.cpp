
#include "ofMain.h"
#include "ofApp.h"

// CineFinder V2 application entry point
int main() {

    // Configure the openFrameworks application window
    ofGLWindowSettings settings;

    settings.setSize(1280, 800);
    settings.windowMode = OF_WINDOW;

#if defined(OF_GL_VERSION_MAJOR) && defined(OF_GL_VERSION_MINOR)
    settings.setGLVersion(OF_GL_VERSION_MAJOR, OF_GL_VERSION_MINOR);
#endif

    // Create the application window
    auto window = ofCreateWindow(settings);

    // Set the application title
    ofSetWindowTitle("CineFinder | Movie Discovery");

    // Initialise the main application
    ofRunApp(window, std::make_shared<ofApp>());

    // Start the openFrameworks application loop
    ofRunMainLoop();

    return 0;
}
