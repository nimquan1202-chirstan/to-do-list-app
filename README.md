# hethongquanly_qt (Qt 6)

Project Qt Widgets (Qt 6) cho bài **Quản lý công việc** với các yêu cầu được nâng cấp:

- UTF-8 end-to-end (tiếng Việt OK).
- Lưu trữ **CSV chuẩn** (escape dấu phẩy/nháy/xuống dòng).
- Load tolerant: dòng lỗi bỏ qua + log cảnh báo (stderr).
- Auto-migrate: thiếu cột trong CSV cũ → gán default.
- Workflow **TODO → DOING → DONE** (DONE có `completed_at` để thống kê).
- Tự tính: `isOverdue`, `isDueToday`, `daysLeft`.
- Hỗ trợ **không có hạn** (due_date rỗng) và **sort due_date**: task không hạn nằm cuối.
- Search **không dấu + không phân biệt hoa thường** trên:
  - title, description, category, tags
- Filter theo:
  - status, category, priority, tag
  - overdue / due today / due range / due in N days (preset 1/3/7 + tuỳ chỉnh)
- Sort theo:
  - due_date / priority / created_at / updated_at / title
- Thống kê cơ bản: tổng, TODO/DOING/DONE, quá hạn, sắp đến hạn 7 ngày, theo category/priority.

## Cách mở & chạy trong Qt Creator (mở là chạy)

1. Mở Qt Creator
2. **File → Open File or Project...**
3. Chọn `CMakeLists.txt`
4. Configure Kit (Qt 6)
5. Run ▶️

## File dữ liệu (tasks.csv)

App sẽ đọc/ghi vào `tasks.csv` **cùng thư mục với executable**.

Trong project này, CMake sẽ tự copy `tasks.csv` (hoặc `resources/sample_tasks.csv` nếu thiếu) sang thư mục build/exe để bạn bấm Run trong Qt Creator là có dữ liệu luôn.

Nếu `tasks.csv` chưa tồn tại, app cũng có cơ chế tự tạo file + header.

> Tip: nếu bạn chạy từ Qt Creator, executable thường nằm trong thư mục build của Qt Creator.

## Ghi chú

- Các file `.cpp` dùng `using namespace std;` theo yêu cầu.
- Không dùng `using namespace std;` trong `.h` (chuẩn C++).

Chúc bạn demo/nộp bài thuận lợi!

## Sample data

Nếu muốn có dữ liệu mẫu để test nhanh:

- Copy `resources/sample_tasks.csv` thành `tasks.csv` (cùng thư mục với executable)
- Run lại app
