# Biến thể 05 — Ngân hàng

Tài khoản có sẵn số dư: `user01` (1000), `user02` (500), `user03` (0); mật khẩu `123456`.

| Lệnh | Thành công |
|---|---|
| `LOGIN <user> <pass>` | `200 OK` |
| `BALANCE` | `200 OK <số dư>` |
| `DEPOSIT <amount>` | `200 OK <số dư mới>` |
| `WITHDRAW <amount>` | `200 OK <số dư mới>` |
| `TRANSFER <user> <amount>` | `200 OK <số dư còn lại>` |
| `QUIT` | `200 OK` |

Mã lỗi: `400 BAD_REQUEST` (số tiền không phải số nguyên dương), `401 UNAUTHORIZED`, `404 USER_NOT_FOUND`,
`409 CONFLICT <lý do>` (`INSUFFICIENT_FUNDS`, `SAME_ACCOUNT`, `ALREADY_LOGGED_IN`, `ACCOUNT_IN_USE`), `500 SERVER_ERROR`.

Yêu cầu: 1 tài khoản chỉ đăng nhập ở 1 client; **số dư giữ nguyên khi thoát/mất kết nối**; số dư không bao giờ âm
kể cả khi nhiều client giao dịch đồng thời.

```
BALANCE               -> 200 OK 1000
WITHDRAW 5000         -> 409 CONFLICT INSUFFICIENT_FUNDS
TRANSFER user09 10    -> 404 USER_NOT_FOUND
TRANSFER user02 300   -> 200 OK 700
```
