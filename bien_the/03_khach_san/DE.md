# Biến thể 03 — Đặt phòng khách sạn

Khách sạn có **10 phòng đánh số 101–110**, trạng thái `EMPTY` hoặc `BOOKED`. Tài khoản `user01..user03` / `123456`.

| Lệnh | Thành công |
|---|---|
| `LOGIN <user> <pass>` | `200 OK` |
| `LOGOUT` | `200 OK` |
| `ROOMS` | `200 OK 101:EMPTY,102:BOOKED,...,110:EMPTY` |
| `CHECKIN <room>` | `200 OK <room>` |
| `CHECKOUT` (**không tham số**) | `200 OK <room vừa trả>` |
| `MY_ROOM` | `200 OK <room>` hoặc `200 OK NONE` |
| `QUIT` | `200 OK` |

Mã lỗi: `400 BAD_REQUEST`, `401 UNAUTHORIZED`, `409 CONFLICT <lý do>`, `500 SERVER_ERROR`.
Lý do 409: `ALREADY_LOGGED_IN`, `ACCOUNT_IN_USE`, `ALREADY_CHECKED_IN`, `ROOM_BOOKED`, `NO_ROOM`.

Yêu cầu: mỗi tài khoản giữ tối đa 1 phòng. **LOGOUT, QUIT hoặc mất kết nối chỉ đăng xuất, KHÔNG trả phòng**;
đăng nhập lại vẫn thấy phòng của mình. Chỉ `CHECKOUT` mới trả phòng.

```
CHECKIN 100  -> 400 BAD_REQUEST
CHECKIN 105  -> 200 OK 105
LOGOUT       -> 200 OK
(đăng nhập lại) MY_ROOM -> 200 OK 105
CHECKOUT     -> 200 OK 105
```
