# Biến thể 10 — Đăng ký tài khoản

Có sẵn `user01`, `user02` / `123456`. Tối đa 20 tài khoản.

| Lệnh | Thành công |
|---|---|
| `REGISTER <user> <pass>` (không cần đăng nhập) | **`201 CREATED`** |
| `LOGIN <user> <pass>` | `200 OK` |
| `LOGOUT` | `200 OK` |
| `CHPASS <old> <new>` | `200 OK` |
| `USERS` | `200 OK user01:ONLINE,user02:OFFLINE,...` |
| `QUIT` | `200 OK` |

Mã lỗi: `400 BAD_REQUEST`, `401 UNAUTHORIZED` (sai mật khẩu / chưa đăng nhập; đổi mật khẩu sai → `401 UNAUTHORIZED WRONG_PASSWORD`),
`409 CONFLICT <lý do>` (`USER_EXISTS`, `ALREADY_LOGGED_IN`, `ACCOUNT_IN_USE`), `500 SERVER_ERROR FULL` (đủ 20 tài khoản).

Yêu cầu: tài khoản mới đăng nhập được ngay; đổi mật khẩu xong thì mật khẩu cũ không dùng được nữa.
