# Biến thể 04 — Đặt vé rạp chiếu phim

Rạp có **5 hàng A–E, mỗi hàng 6 ghế** (mã ghế `A1`..`E6`), trạng thái `FREE` hoặc `BOOKED`.
Tài khoản `user01..user03` / `123456`. **Khi kết nối thành công, server gửi `200 OK`.**

| Lệnh | Thành công |
|---|---|
| `LOGIN <user> <pass>` | `200 OK` |
| `SEATS` | `200 OK`, mỗi hàng ghế 1 dòng `A1:FREE,A2:BOOKED,...`, rồi `END` |
| `BOOK <seat>` | `200 OK <seat>` |
| `CANCEL <seat>` | `200 OK <seat>` |
| `MY_SEATS` | `200 OK A1,B3` hoặc `200 OK NONE` |
| `QUIT` | `200 OK` |

Mã lỗi: `400 BAD_REQUEST` (mã ghế sai), `401 UNAUTHORIZED`, `409 CONFLICT <lý do>`, `503 SERVER_BUSY`.
Lý do 409: `ALREADY_LOGGED_IN`, `ACCOUNT_IN_USE`, `SEAT_TAKEN`, `LIMIT_REACHED`, `NOT_YOUR_SEAT`.

Yêu cầu: **mỗi tài khoản đặt tối đa 2 ghế**; chỉ huỷ ghế của mình; QUIT/mất kết nối → huỷ toàn bộ ghế của tài khoản.

```
BOOK A1  -> 200 OK A1
BOOK B3  -> 200 OK B3
BOOK C1  -> 409 CONFLICT LIMIT_REACHED
BOOK F1  -> 400 BAD_REQUEST
SEATS    -> 200 OK / A1:BOOKED,A2:FREE,... / B1:... / ... / END
```
