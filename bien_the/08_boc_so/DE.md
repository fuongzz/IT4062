# Biến thể 08 — Bốc số xếp hàng (có phân quyền)

Tài khoản: `admin` / `admin123` (**ADMIN**), `user01..user03` / `123456` (**USER**).

| Lệnh | Ai dùng | Thành công |
|---|---|---|
| `LOGIN <user> <pass>` | mọi người | `200 OK ADMIN` hoặc `200 OK USER` |
| `TAKE` | USER | `200 OK <số thứ tự>` |
| `CANCEL` | USER | `200 OK <số vừa huỷ>` |
| `STATUS` | mọi người | `200 OK SERVING <số đang phục vụ> WAITING <số người chờ>` |
| `NEXT` | ADMIN | `200 OK <số> <user>`; **người được gọi nhận `CALL <số>`** |
| `QUIT` | mọi người | `200 OK` |

Mã lỗi: `400 BAD_REQUEST`, `401 UNAUTHORIZED`, **`403 FORBIDDEN` (sai quyền)**, `409 CONFLICT <lý do>`
(`ALREADY_IN_QUEUE`, `NOT_IN_QUEUE`, `QUEUE_EMPTY`, ...), `500 SERVER_ERROR`.

Yêu cầu: số thứ tự tăng dần, không cấp lại; gọi theo thứ tự đến trước; QUIT/mất kết nối → rời hàng đợi.
Client phải nhận được `CALL` ngay cả khi đang chờ nhập lệnh (dùng `select()`).
