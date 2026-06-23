#include <QApplication>
#include <QCoreApplication>
#include <QString>

#include <iostream>

// Nếu bạn muốn bật UTF-8 cho console trên Windows khi chạy từ terminal:
// - Bật macro này trong CMake:
//   target_compile_definitions(${PROJECT_NAME} PRIVATE ENABLE_WINDOWS_CONSOLE_UTF8)
// NOTE: Chỉ include windows.h khi thực sự cần, để tránh xung đột tên (MinGW/Qt).
#if defined(_WIN32) && defined(ENABLE_WINDOWS_CONSOLE_UTF8)
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#endif

#include "data/CsvTaskRepository.h"
#include "service/TaskService.h"
#include "ui/MainWindow.h"

using namespace std;

static void enableUtf8ConsoleIfNeeded() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

#if defined(_WIN32) && defined(ENABLE_WINDOWS_CONSOLE_UTF8)
    // Chỉ bật khi bạn chủ động enable macro, để tránh lỗi WinAPI/MinGW trong Qt GUI.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

int main(int argc, char *argv[]) {
    enableUtf8ConsoleIfNeeded();

    QApplication app(argc, argv);

    // tasks.csv nằm cùng thư mục với file .exe
    QString csvPath = QCoreApplication::applicationDirPath() + "/tasks.csv";

    CsvTaskRepository repo(csvPath.toUtf8().toStdString());
    TaskService service(&repo);

    // Smoke test: thấy khi chạy từ terminal hoặc khi Qt Creator hiển thị stdout
    cout << u8"Khoi dong: Quan ly cong viec (Qt 6) - tieng Viet OK ✅\n";

    MainWindow w(&service);
    w.show();

    return app.exec();
}
// ok