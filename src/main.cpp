#include "Core/Application.h"

#include <QSurfaceFormat>

#include <clocale>

int main(int argc, char *argv[])
{
    // libmpv requires the C locale for correct number parsing.
    std::setlocale(LC_NUMERIC, "C");

    // Request a modern OpenGL context before any window is created.
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setSwapInterval(1);
    QSurfaceFormat::setDefaultFormat(format);

    Application app(argc, argv);

    // Re-apply after QApplication construction (Qt may reset it on some platforms).
    std::setlocale(LC_NUMERIC, "C");

    return app.run();
}
