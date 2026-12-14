# Biến thể 06 — Phòng chat

Tài khoản `user01..user03` / `123456`. **Server chủ động gửi tin cho các client khác** (client phải vừa nhận
bàn phím vừa nhận socket, dùng `select()`).

| Lệnh | Người gửi nhận | Người khác nhận |
|---|---|---|
| `LOGIN <user> <pass>` | `200 OK` | `NOTICE JOIN <user>` |
| `SEND <tin nhắn có dấu cách>` | `200 OK` | `MSG <user gửi> <tin nhắn>` |
| `PM <user> <tin nhắn>` | `200 OK` | chỉ người nhận: `PM <user gửi> <tin nhắn>` |
| `WHO` | `200 OK user01,user02` | — |
| `QUIT` | `200 OK` | `NOTICE LEAVE <user>` |

Mã lỗi: `400 BAD_REQUEST` (tin nhắn rỗng, sai lệnh), `401 UNAUTHORIZED`, `404 USER_NOT_FOUND` (PM tới người
không online), `409 CONFLICT <lý do>`, `500 SERVER_ERROR`.

Yêu cầu: chỉ client đã đăng nhập mới nhận tin; mất kết nối cũng phải báo `NOTICE LEAVE`.
