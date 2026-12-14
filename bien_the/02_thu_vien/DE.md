# Biến thể 02 — Mượn sách thư viện

Quản lý **10 cuốn sách (1–10)**, trạng thái `AVAILABLE` hoặc `BORROWED`. Tài khoản: `user01`, `user02`, `user03`
(mật khẩu `123456`), **`user04` (mật khẩu `abc123`)**. Server không gửi gì khi client kết nối.

| Lệnh | Thành công |
|---|---|
| `LOGIN <user> <pass>` | `200 OK` |
| `BOOKS` | `200 OK 1:AVAILABLE,2:BORROWED,...,10:AVAILABLE` |
| `BORROW <id>` | `200 OK <id>` |
| `RETURN <id>` | `200 OK <id>` |
| `MY_BOOK` | `200 OK <id>` hoặc `200 OK NONE` |
| `WHO <id>` | `200 OK <user đang mượn>` hoặc `200 OK NONE` |
| `QUIT` | `200 OK` |

Mã lỗi: `400 BAD_REQUEST`, `401 UNAUTHORIZED`, `409 CONFLICT <lý do>`, `500 SERVER_ERROR`.
Lý do 409: `ALREADY_LOGGED_IN`, `ACCOUNT_IN_USE`, `ALREADY_BORROWING`, `BOOK_BORROWED`, `NOT_YOUR_BOOK`.

Yêu cầu: phải LOGIN trước; 1 tài khoản chỉ đăng nhập ở 1 client và mượn tối đa 1 cuốn; chỉ trả sách của mình;
QUIT hoặc mất kết nối → tự trả sách và giải phóng tài khoản.

```
BORROW 3   -> 200 OK 3
BORROW 3   -> 409 CONFLICT BOOK_BORROWED      (người khác)
WHO 3      -> 200 OK user01
RETURN 4   -> 409 CONFLICT NOT_YOUR_BOOK
```
