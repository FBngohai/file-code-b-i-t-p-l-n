# Domain Docs

How the engineering skills should consume this repo's domain documentation when exploring the codebase.

## Before exploring, read these

- **`GLOSSARY.md`** at the repo root, or
- **`GLOSSARY-MAP.md`** at the repo root if it exists: it points at one `GLOSSARY.md` per context. Read each one relevant to the topic.
- **`docs/adr/`**: read ADRs that touch the area you're about to work in. In multi-context repos, also check `src/<context>/docs/adr/` for context-scoped decisions.

If any of these files don't exist, **proceed silently**. Don't flag their absence; don't suggest creating them upfront. The `/domain-modeling` skill (reached via `/grill-with-docs` and `/improve-codebase-architecture`) creates them lazily when terms or decisions actually get resolved.

## File structure

Single-context repo (most repos):

```
/
├── GLOSSARY.md
├── docs/adr/
│   ├── 0001-event-sourced-orders.md
│   └── 0002-postgres-for-write-model.md
└── src/
```

Multi-context repo (presence of `GLOSSARY-MAP.md` at the root):

```
/
├── GLOSSARY-MAP.md
├── docs/adr/                          ← system-wide decisions
└── src/
    ├── ordering/
    │   ├── GLOSSARY.md
    │   └── docs/adr/                  ← context-specific decisions
    └── billing/
        ├── GLOSSARY.md
        └── docs/adr/
```

## Use the glossary's vocabulary

When your output names a domain concept (in an issue title, a refactor proposal, a hypothesis, a test name), use the term as defined in `GLOSSARY.md`. Don't drift to synonyms the glossary explicitly avoids.

If the concept you need isn't in the glossary yet, that's a signal: either you're inventing language the project doesn't use (reconsider) or there's a real gap (note it for `/domain-modeling`).

## Flag ADR conflicts

If your output contradicts an existing ADR, surface it explicitly rather than silently overriding:

> _Contradicts ADR-0007 (event-sourced orders), but worth reopening because…_


2.1 Lựa chọn cấu trúc dữ liệu
Chương trình được xây dựng để quản lý và xử lý đơn hàng cho cửa hàng trực tuyến, trong đó mỗi đơn hàng gồm nhiều thông tin (mã đơn hàng, mã khách hàng, thời gian đặt hàng, tổng tiền và trạng thái đơn hàng).
Vì số lượng đơn hàng có thể thay đổi liên tục trong quá trình hoạt động của cửa hàng nên việc sử dụng mảng tĩnh là không phù hợp.
Do đó, danh sách liên kết đơn (Singly Linked List) được chọn làm cấu trúc dữ liệu chính vì có các ưu điểm:
Kích thước linh hoạt: Có thể thêm đơn hàng mới dễ dàng trong quá trình chạy.
Tiết kiệm bộ nhớ: Chỉ cấp phát khi cần thêm đơn hàng mới.
Thuận tiện trong việc sắp xếp: Chỉ cần thay đổi liên kết giữa các nút mà không cần hoán đổi dữ liệu của đơn hàng.
Dễ mở rộng: Có thể thêm các trường thông tin khác mà không ảnh hưởng đến cấu trúc tổng thể.
Ngoài ra, chương trình còn sử dụng hai cấu trúc dữ liệu:
Hàng đợi (Queue): Quản lý các đơn hàng đang chờ xử lý theo nguyên tắc FIFO (First In, First Out – Vào trước, ra trước), đảm bảo đơn hàng được đặt trước sẽ được xử lý trước.
Ngăn xếp (Stack): Quản lý các đơn hàng đã hủy theo nguyên tắc LIFO (Last In, First Out – Vào sau, ra trước), cho phép khôi phục đơn hàng vừa hủy gần nhất.
Cấu trúc được sử dụng trong chương trình:
typedef enum {
    STATUS_PENDING,
    STATUS_PROCESSED,
    STATUS_CANCELED
} TrangThaiDon;

typedef struct {
    char id[MAX_ID];
    char customer_id[MAX_CUSTOMER_ID];
    char placed_at[MAX_TIME];
    long long total;
    TrangThaiDon status;
} DonHang;