# Biến thể 09 — Bỏ phiếu bầu lớp trưởng

Tài khoản `sv01..sv05` (**không mật khẩu**, cho phép nhiều kết nối dùng chung). Ứng viên: 1 An, 2 Binh, 3 Chi, 4 Dung.
**Khi kết nối, server gửi `200 OK`.**

| Lệnh | Thành công |
|---|---|
| `LOGIN <mã sv>` | `200 OK` |
| `CANDIDATES` | `200 OK 1:An,2:Binh,3:Chi,4:Dung` |
| `VOTE <id>` | `200 OK <id>` |
| `RESULT` | `200 OK An:2,Binh:0,Chi:1,Dung:0` |
| `QUIT` | `200 OK` |

Mã lỗi: `400 BAD_REQUEST`, `401 NOT_LOGGED_IN`, `403 INVALID_ACCOUNT`, `404 CANDIDATE_NOT_FOUND`,
`409 ALREADY_VOTED`, `503 SERVER_BUSY`.

Yêu cầu: **mỗi mã sinh viên chỉ bầu 1 lần duy nhất**, kể cả thoát ra đăng nhập lại hoặc dùng kết nối khác.
