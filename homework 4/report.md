# 41443104
# 作業四 Sparse Matrix（Circular Linked List）

## 解題說明

這次作業使用 **C++ 環狀鏈結串列** 儲存稀疏矩陣，只記錄非零元素 `(row, col, value)`，避免儲存大量的 `0`。每個節點透過 `rowLink` 和 `colLink` 連成兩條不同排序的環狀串列。

另外，這次也使用 **Header Node（表頭節點）** 作為兩條串列共同的起點與終點，讓空矩陣和一般矩陣都能使用相同的走訪方式。

實作的功能：

1. 矩陣輸入與輸出（`operator>>`、`operator<<`）
2. 複製建構子（Copy Constructor）、賦值運算子（Assignment Operator）與解構子（Destructor）
3. 矩陣加法（`+`）、減法（`-`）、乘法（`*`）
4. 矩陣轉置（`Transpose()`）
5. 使用 `while` 和 `switch` 建立互動式功能選單

---

## Algorithm Design & Programming

這次我使用 C++ 建立一個 `Matrix` 類別，利用附表頭節點（Header Node）的環狀鏈結串列來儲存稀疏矩陣。每個非零元素都使用一個 `Node` 表示，並透過 `rowLink` 和 `colLink` 建立兩種不同排序的串列。

- **資料結構**：`Node` 儲存 `row`、`col`、`value`、`rowLink`、`colLink`。`rowLink` 依 `(row, col)` 排序，`colLink` 依 `(col, row)` 排序。
- **Header Node**：`initHeader()` 建立表頭，並將矩陣維度存入 Header。空矩陣時兩條連結都指向 Header 本身。
- **插入與刪除**：`insert()` 維持兩條串列的排序；相同座標更新數值，數值變成 `0` 就刪除節點。`clear()` 只沿 `rowLink` 刪除，避免重複釋放。
- **複製與指派**：`copyFrom()` 重新建立節點完成深層複製；`operator=` 先檢查自我指派，再清除舊資料並複製來源。
- **輸入與輸出**：輸入 `rows cols numTerms`，再讀取 `numTerms` 筆三元組；輸出時以二維矩陣顯示，沒有節點的位置補 `0`。
- **加減法**：使用雙指標合併排序串列；減法遇到 B 獨有的元素時取負號。
- **乘法**：先轉置 B，再計算 A 的列與轉置後 B 的列之間的內積。
- **轉置**：依序掃描原矩陣各欄，交換 row、col 後插入新矩陣。
---
## 程式實作

```cpp
#include <iostream>
using namespace std;

// 稀疏矩陣節點：同時串接在列環狀串列（rowLink）與欄環狀串列（colLink）
struct Node
{
    int row;        // 元素所在列索引（0-based）
    int col;        // 元素所在欄索引（0-based）
    int value;      // 非零元素值

    Node* rowLink;  // 指向同一列（或回到表頭）的下一個節點
    Node* colLink;  // 指向同一欄（或回到表頭）的下一個節點
};

class Matrix
{
private:
    int rows;       // 矩陣總列數
    int cols;       // 矩陣總欄數
    Node* header;   // 主表頭節點（同時存維度資訊並作為環狀串列起點/終點）

    // 初始化表頭節點，讓 rowLink 與 colLink 都先指向自己形成空環
    void initHeader()
    {
        header = new Node;
        header->row = rows;
        header->col = cols;
        header->value = 0;
        header->rowLink = header;
        header->colLink = header;
    }

    // 從另一個 Matrix 複製維度與所有非零節點（供複製建構子與指派運算子共用）
    void copyFrom(const Matrix& a)
    {
        rows = a.rows;
        cols = a.cols;
        initHeader();

        Node* current = a.header->rowLink;
        while (current != a.header)
        {
            insert(current->row, current->col, current->value);
            current = current->rowLink;
        }
    }

public:
    // 建構子：建立 r x c 的空稀疏矩陣（負數維度會歸零）
    Matrix(int r = 0, int c = 0) : rows(r), cols(c), header(nullptr)
    {
        if (rows < 0) rows = 0; // 若輸入負列數則歸零
        if (cols < 0) cols = 0; // 若輸入負欄數則歸零
        initHeader();
    }

    // 插入、更新或刪除指定位置的元素（稀疏矩陣不儲存 0）
    void insert(int r, int c, int v)
    {
        // 邊界檢查：超出矩陣範圍直接略過
        if (r < 0 || r >= rows || c < 0 || c >= cols)
            return;

        Node* prev = header;
        Node* current = header->rowLink;

        // 沿 rowLink 尋找 (r, c) 的插入點，維持依 row、col 遞增
        while (current != header)
        {
            if (current->row > r) // 目前節點已超過目標列，停止往後找
                break;
            if (current->row == r && current->col >= c) // 同列且欄位已達或超過目標欄，停止
                break;
            prev = current;
            current = current->rowLink;
        }

        // 若該座標已存在節點：非零則更新，為 0 則從兩條環狀串列移除並釋放
        if (current != header && current->row == r && current->col == c)
        {
            if (v != 0) // 新值非零：直接覆蓋原數值
            {
                current->value = v;
                return;
            }

            // 從 rowLink 摘除
            prev->rowLink = current->rowLink;

            // 找到 colLink 的前驅節點並摘除
            Node* colPrev = header;
            while (colPrev->colLink != current)
            {
                colPrev = colPrev->colLink;
            }
            colPrev->colLink = current->colLink;

            delete current;
            return;
        }

        // 新位置若值為 0，不需建立節點
        if (v == 0)
            return;

        // 建立新節點並填入資料
        Node* newNode = new Node;
        newNode->row = r;
        newNode->col = c;
        newNode->value = v;

        // 接進 rowLink
        newNode->rowLink = current;
        prev->rowLink = newNode;

        // 沿 colLink 尋找插入位置，維持依 col、row 遞增
        Node* colPrev = header;
        Node* colCurrent = header->colLink;
        while (colCurrent != header)
        {
            if (colCurrent->col > c) // 目前節點已超過目標欄，停止往後找
                break;
            if (colCurrent->col == c && colCurrent->row >= r) // 同欄且列數已達或超過目標列，停止
                break;
            colPrev = colCurrent;
            colCurrent = colCurrent->colLink;
        }

        // 接進 colLink
        newNode->colLink = colCurrent;
        colPrev->colLink = newNode;
    }

    // 取得指定位置的數值；若不存在（即為 0）則回傳 0
    int getValue(int r, int c) const
    {
        Node* current = header->rowLink;
        while (current != header)
        {
            if (current->row == r && current->col == c) // 找到目標座標
                return current->value;
            if (current->row > r) // 已超過目標列，提前結束搜尋
                break;
            current = current->rowLink;
        }
        return 0;
    }

    // 清空所有資料節點，但保留 header 並重設為空環
    void clear()
    {
        if (!header) return; // 表頭尚未建立則直接返回

        Node* current = header->rowLink;
        while (current != header)
        {
            Node* next = current->rowLink;
            delete current;
            current = next;
        }

        header->rowLink = header;
        header->colLink = header;
    }

    // 解構子：釋放所有資料節點與主表頭
    ~Matrix()
    {
        clear();
        delete header;
        header = nullptr;
    }

    // 複製建構子：深拷貝另一個矩陣
    Matrix(const Matrix& a) : rows(0), cols(0), header(nullptr)
    {
        copyFrom(a);
    }

    // 指派運算子：處理自我指派後，釋放舊資源並深拷貝 a
    Matrix& operator=(const Matrix& a)
    {
        if (this == &a) // 自我指派防護（如 A = A）
            return *this;

        clear();
        delete header;
        header = nullptr;
        copyFrom(a);
        return *this;
    }

    int getRows() const { return rows; } // 回傳列數
    int getCols() const { return cols; } // 回傳欄數

    // 矩陣加法：使用雙指標依 (row, col) 順序合併兩個串列
    Matrix operator+(const Matrix& b) const
    {
        Matrix result(rows, cols);
        if (rows != b.rows || cols != b.cols) // 維度不合回傳空矩陣
            return result;

        Node* p = header->rowLink;
        Node* q = b.header->rowLink;

        // 同時走訪兩矩陣的非零項
        while (p != header && q != b.header)
        {
            if (p->row == q->row && p->col == q->col) // 同座標：相加
            {
                int sum = p->value + q->value;
                if (sum != 0) // 和不為 0 才存入結果
                    result.insert(p->row, p->col, sum);
                p = p->rowLink;
                q = q->rowLink;
            }
            else if (p->row < q->row || (p->row == q->row && p->col < q->col)) // p 座標較前：先取 A
            {
                result.insert(p->row, p->col, p->value);
                p = p->rowLink;
            }
            else // q 座標較前：先取 B
            {
                result.insert(q->row, q->col, q->value);
                q = q->rowLink;
            }
        }

        // 補齊 *this 剩餘節點
        while (p != header)
        {
            result.insert(p->row, p->col, p->value);
            p = p->rowLink;
        }

        // 補齊 b 剩餘節點
        while (q != b.header)
        {
            result.insert(q->row, q->col, q->value);
            q = q->rowLink;
        }

        return result;
    }

    // 矩陣減法：邏輯同加法，同座標相減、B 獨有項取負號
    Matrix operator-(const Matrix& b) const
    {
        Matrix result(rows, cols);
        if (rows != b.rows || cols != b.cols) // 維度不合回傳空矩陣
            return result;

        Node* p = header->rowLink;
        Node* q = b.header->rowLink;

        while (p != header && q != b.header)
        {
            if (p->row == q->row && p->col == q->col) // 同座標：相減
            {
                int diff = p->value - q->value;
                if (diff != 0) // 差不為 0 才存入結果
                    result.insert(p->row, p->col, diff);
                p = p->rowLink;
                q = q->rowLink;
            }
            else if (p->row < q->row || (p->row == q->row && p->col < q->col)) // p 座標較前：取 A
            {
                result.insert(p->row, p->col, p->value);
                p = p->rowLink;
            }
            else // q 座標較前：取 -B
            {
                result.insert(q->row, q->col, -q->value);
                q = q->rowLink;
            }
        }

        while (p != header)
        {
            result.insert(p->row, p->col, p->value);
            p = p->rowLink;
        }

        while (q != b.header)
        {
            result.insert(q->row, q->col, -q->value);
            q = q->rowLink;
        }

        return result;
    }

    // 矩陣乘法：先轉置 b，再用雙指標計算 A 的第 i 列與 B^T 的第 j 列內積
    Matrix operator*(const Matrix& b) const
    {
        Matrix result(rows, b.cols);
        if (cols != b.rows) // 內維度不合回傳空矩陣
            return result;

        Matrix bt = b.Transpose();

        for (int i = 0; i < rows; ++i)
        {
            // 定位 A 第 i 列的第一個節點
            Node* rowStartA = header->rowLink;
            while (rowStartA != header && rowStartA->row < i)
            {
                rowStartA = rowStartA->rowLink;
            }
            if (rowStartA == header || rowStartA->row > i) // A 的第 i 列全為 0，跳過
                continue;

            for (int j = 0; j < b.cols; ++j)
            {
                // 定位 B^T 第 j 列（即原 B 第 j 欄）的第一個節點
                Node* rowStartB = bt.header->rowLink;
                while (rowStartB != bt.header && rowStartB->row < j)
                {
                    rowStartB = rowStartB->rowLink;
                }
                if (rowStartB == bt.header || rowStartB->row > j) // B 的第 j 欄全為 0，跳過
                    continue;

                Node* p = rowStartA;
                Node* q = rowStartB;
                int sum = 0;

                // 合併同欄索引做內積
                while (p != header && p->row == i && q != bt.header && q->row == j)
                {
                    if (p->col == q->col) // 同位置相乘並累加
                    {
                        sum += p->value * q->value;
                        p = p->rowLink;
                        q = q->rowLink;
                    }
                    else if (p->col < q->col)
                    {
                        p = p->rowLink;
                    }
                    else
                    {
                        q = q->rowLink;
                    }
                }

                if (sum != 0) // 內積非零才插入結果矩陣
                    result.insert(i, j, sum);
            }
        }

        return result;
    }

    // 矩陣轉置：依原欄位 c 由小到大收集，確保輸出仍依列、列內依欄遞增
    Matrix Transpose() const
    {
        Matrix result(cols, rows);

        for (int c = 0; c < cols; ++c)
        {
            Node* current = header->rowLink;
            while (current != header)
            {
                if (current->col == c) // 挑出屬於第 c 欄的元素，轉置為 (c, row)
                {
                    result.insert(current->col, current->row, current->value);
                }
                current = current->rowLink;
            }
        }

        return result;
    }

    friend istream& operator>>(istream& is, Matrix& m);
    friend ostream& operator<<(ostream& os, const Matrix& m);
};

// 輸入運算子：先讀 rows cols numTerms，再依序讀入 numTerms 筆 (row, col, value)
istream& operator>>(istream& is, Matrix& m)
{
    int r, c, numTerms;
    if (!(is >> r >> c >> numTerms) || r < 0 || c < 0 || numTerms < 0) // 維度或數量讀取失敗／為負數
    {
        is.setstate(ios::failbit);
        return is;
    }

    Matrix temp(r, c);

    int row, col, value;

    for (int i = 0; i < numTerms; ++i)
    {
        if (!(is >> row >> col >> value)) // 三元組資料不足或型別錯誤
        {
            is.setstate(ios::failbit);
            return is;
        }

        // 只檢查座標是否在合法範圍內，允許非遞增輸入（由 insert 自動排序）
        if (row < 0 || row >= r || col < 0 || col >= c)
        {
            is.setstate(ios::failbit);
            return is;
        }

        temp.insert(row, col, value);
    }

    m = temp;
    return is;
}

// 輸出運算子：以二維矩陣排版印出（缺漏位置補 0）
ostream& operator<<(ostream& os, const Matrix& m)
{
    os << "(" << m.rows << " x " << m.cols << ")\n";

    Node* current = m.header->rowLink;

    for (int r = 0; r < m.rows; ++r)
    {
        for (int c = 0; c < m.cols; ++c)
        {
            if (current != m.header && current->row == r && current->col == c) // 命中非零節點，印出值並前移
            {
                os << current->value;
                current = current->rowLink;
            }
            else // 該位置為 0
            {
                os << 0;
            }

            if (c + 1 < m.cols) // 非行尾才補空白分隔
                os << " ";
        }
        os << "\n";
    }

    return os;
}

int main()
{
    Matrix A, B;
    int choice = -1;

    // 讀入矩陣 A
    cout << "Enter Matrix A (rows cols count, then r c val):" << endl;
    if (!(cin >> A)) // 矩陣 A 格式錯誤，提早結束
    {
        cout << "Invalid Matrix A!" << endl;
        return 1;
    }

    // 讀入矩陣 B
    cout << "Enter Matrix B (rows cols count, then r c val):" << endl;
    if (!(cin >> B)) // 矩陣 B 格式錯誤，提早結束
    {
        cout << "Invalid Matrix B!" << endl;
        return 1;
    }

    // 互動式運算選單
    while (choice != 0)
    {
        cout << "\n=== Sparse Matrix Menu ===" << endl;
        cout << "1. A + B" << endl;
        cout << "2. A - B" << endl;
        cout << "3. A * B" << endl;
        cout << "4. Transpose" << endl;
        cout << "5. Display" << endl;
        cout << "0. Exit" << endl;
        cout << "Choice: ";

        if (!(cin >> choice)) { // 選單輸入非整數，提早結束
            cout << "Invalid choice!" << endl;
            return 1;
        }

        switch (choice)
        {
        case 1: // 加法
            if (A.getRows() == B.getRows() && A.getCols() == B.getCols()) // 同維度才可相加
            {
                cout << "\nA + B:" << endl;
                cout << (A + B);
            }
            else
            {
                cout << "Matrix size mismatch!" << endl;
            }
            break;

        case 2: // 減法
            if (A.getRows() == B.getRows() && A.getCols() == B.getCols()) // 同維度才可相減
            {
                cout << "\nA - B:" << endl;
                cout << (A - B);
            }
            else
            {
                cout << "Matrix size mismatch!" << endl;
            }
            break;

        case 3: // 乘法
            if (A.getCols() == B.getRows()) // A 欄數需等於 B 列數才可相乘
            {
                cout << "\nA * B:" << endl;
                cout << (A * B);
            }
            else
            {
                cout << "Matrix size mismatch!" << endl;
            }
            break;

        case 4: // 轉置
            cout << "\nTranspose of A:" << endl;
            cout << A.Transpose();

            cout << "\nTranspose of B:" << endl;
            cout << B.Transpose();
            break;

        case 5: // 顯示 A 與 B
            cout << "\nMatrix A:" << endl;
            cout << A;

            cout << "\nMatrix B:" << endl;
            cout << B;
            break;

        case 0: // 離開程式
            cout << "Exit..." << endl;
            break;

        default:
            cout << "Invalid choice!" << endl;
        }
    }

    return 0;
}
```


---

## 測試與驗證

### 輸入
---
以下使用兩個 3 × 3 矩陣測試。
```text
輸入矩陣 A (矩陣大小(行 列) 資料, 然後 列 行 數值):
3 3 3
0 1 2
1 0 4
2 1 6
輸入矩陣 B (矩陣大小(行 列) 資料, 然後 列 行 數值):
3 3 4
1 0 2
0 2 4
2 1 8
2 0 6
```
---
### 輸出
---
####  Display
```text
=== Sparse Matrix Menu ===
1. A + B
2. A - B
3. A * B
4. Transpose
5. Display
0. Exit
選擇: 5

矩陣 A:
(3 x 3)
0 2 0
4 0 0
0 6 0

矩陣 B:
(3 x 3)
0 0 4
2 0 0
6 8 0
```
####  Transpose
```text
=== Sparse Matrix Menu ===
1. A + B
2. A - B
3. A * B
4. Transpose
5. Display
0. Exit
選擇: 4

A 矩陣轉置:
(3 x 3)
0 4 0
2 0 6
0 0 0

B 矩陣轉置:
(3 x 3)
0 2 6
0 0 8
4 0 0
```
####  A + B
```text
=== Sparse Matrix Menu ===
1. A + B
2. A - B
3. A * B
4. Transpose
5. Display
0. Exit
選擇: 1

A + B:
(3 x 3)
0 2 4
6 0 0
6 14 0
```
####  A - B
```text
=== Sparse Matrix Menu ===
1. A + B
2. A - B
3. A * B
4. Transpose
5. Display
0. Exit
選擇: 2

A - B:
(3 x 3)
0 2 -4
2 0 0
-6 -2 0
```
####  A * B
```text
=== Sparse Matrix Menu ===
1. A + B
2. A - B
3. A * B
4. Transpose
5. Display
0. Exit
選擇: 3

A * B:
(3 x 3)
4 0 0
0 0 16
12 0 0
```
####  Exit
```text
=== Sparse Matrix Menu ===
1. A + B
2. A - B
3. A * B
4. Transpose
5. Display
0. Exit
選擇: 0
Exit...
```
---
## 效能分析（Big-O）

令 `a`、`b` 為 A、B 的非零元素數；`t` 為單一矩陣非零元素數；`n` 為輸入三元組筆數；`m` 為 A 的列數；`p` 為 B 的欄數；`s` 為結果的非零元素數。

| 函式 | 最壞時間複雜度（上界） | 原因 |
| --- | --- | --- |
| 建構子 / `initHeader()` | $O(1)$ | 建立一個 Header |
| `insert()` | $O(t)$ | 沿串列尋找位置 |
| `clear()` / 解構子 | $O(t)$ | 刪除每個資料節點一次 |
| 複製建構子 | $O(t^2)$ | 逐項呼叫 `insert()` |
| 賦值運算子 | $O(t_{old}+t_{source}^2)$ | 清除舊資料並深層複製 |
| `operator>>` | $O(n^2)$ | 每筆三元組呼叫 `insert()` |
| `operator<<` | $O(rows	imes cols+t)$ | 印出所有位置並走訪非零節點 |
| `operator+` / `operator-` | $O((a+b)^2)$ | 雙指標合併後仍需逐項插入 |
| `Transpose()` | $O(cols	imes t+t^2)$ | 每一欄重新走訪原串列，並插入結果 |
| `operator*` | $O(pb+b^2+mp(a+b)+s^2)$ | 轉置 B、逐列內積與插入結果 |

這些是目前實作的保守上界，實際時間會受到非零元素分布影響。與一般二維陣列需要 $O(rows	imes cols)$ 儲存空間相比，本次串列表示法的節點空間為 $O(t)$；但列、欄索引的搜尋會增加運算成本。

---
## 效能量測

我使用 AI 生成的測量程式，透過 `<chrono>` 測量不同規模下稀疏矩陣的執行時間，並使用 `<random>` 自動產生測試資料。

```cpp
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>
using namespace std;
using Clock = chrono::steady_clock;

struct Node {
    int row, col, value;
    Node* rowLink;
    Node* colLink;
};

class Matrix {
    int rows, cols;
    Node* header;

    void initHeader() {
        header = new Node{ rows, cols, 0, nullptr, nullptr };
        header->rowLink = header;
        header->colLink = header;
    }
    void copyFrom(const Matrix& a) {
        rows = a.rows;
        cols = a.cols;
        initHeader();
        for (Node* p = a.header->rowLink; p != a.header; p = p->rowLink)
            insert(p->row, p->col, p->value);
    }
public:
    Matrix(int r = 0, int c = 0) : rows(max(0, r)), cols(max(0, c)), header(nullptr) {
        initHeader();
    }
    void insert(int r, int c, int v) {
        if (r < 0 || r >= rows || c < 0 || c >= cols) return;
        Node* prev = header;
        Node* cur = header->rowLink;
        while (cur != header) {
            if (cur->row > r || (cur->row == r && cur->col >= c)) break;
            prev = cur;
            cur = cur->rowLink;
        }
        if (cur != header && cur->row == r && cur->col == c) {
            if (v != 0) { cur->value = v; return; }
            prev->rowLink = cur->rowLink;
            Node* cp = header;
            while (cp->colLink != cur) cp = cp->colLink;
            cp->colLink = cur->colLink;
            delete cur;
            return;
        }
        if (v == 0) return;
        Node* node = new Node{ r, c, v, cur, nullptr };
        prev->rowLink = node;
        Node* cp = header;
        Node* cq = header->colLink;
        while (cq != header) {
            if (cq->col > c || (cq->col == c && cq->row >= r)) break;
            cp = cq;
            cq = cq->colLink;
        }
        node->colLink = cq;
        cp->colLink = node;
    }
    void clear() {
        if (!header) return;
        Node* p = header->rowLink;
        while (p != header) {
            Node* next = p->rowLink;
            delete p;
            p = next;
        }
        header->rowLink = header;
        header->colLink = header;
    }
    ~Matrix() { clear(); delete header; }
    Matrix(const Matrix& a) : rows(0), cols(0), header(nullptr) { copyFrom(a); }
    Matrix& operator=(const Matrix& a) {
        if (this == &a) return *this;
        clear();
        delete header;
        header = nullptr;
        copyFrom(a);
        return *this;
    }
    Matrix operator+(const Matrix& b) const {
        Matrix result(rows, cols);
        if (rows != b.rows || cols != b.cols) return result;
        Node* p = header->rowLink;
        Node* q = b.header->rowLink;
        while (p != header && q != b.header) {
            if (p->row == q->row && p->col == q->col) {
                result.insert(p->row, p->col, p->value + q->value);
                p = p->rowLink; q = q->rowLink;
            }
            else if (p->row < q->row || (p->row == q->row && p->col < q->col)) {
                result.insert(p->row, p->col, p->value);
                p = p->rowLink;
            }
            else {
                result.insert(q->row, q->col, q->value);
                q = q->rowLink;
            }
        }
        while (p != header) { result.insert(p->row, p->col, p->value); p = p->rowLink; }
        while (q != b.header) { result.insert(q->row, q->col, q->value); q = q->rowLink; }
        return result;
    }
    Matrix operator-(const Matrix& b) const {
        Matrix result(rows, cols);
        if (rows != b.rows || cols != b.cols) return result;
        Node* p = header->rowLink;
        Node* q = b.header->rowLink;
        while (p != header && q != b.header) {
            if (p->row == q->row && p->col == q->col) {
                result.insert(p->row, p->col, p->value - q->value);
                p = p->rowLink; q = q->rowLink;
            }
            else if (p->row < q->row || (p->row == q->row && p->col < q->col)) {
                result.insert(p->row, p->col, p->value);
                p = p->rowLink;
            }
            else {
                result.insert(q->row, q->col, -q->value);
                q = q->rowLink;
            }
        }
        while (p != header) { result.insert(p->row, p->col, p->value); p = p->rowLink; }
        while (q != b.header) { result.insert(q->row, q->col, -q->value); q = q->rowLink; }
        return result;
    }
    Matrix Transpose() const {
        Matrix result(cols, rows);
        for (int c = 0; c < cols; ++c) {
            for (Node* p = header->rowLink; p != header; p = p->rowLink)
                if (p->col == c) result.insert(p->col, p->row, p->value);
        }
        return result;
    }
    Matrix operator*(const Matrix& b) const {
        Matrix result(rows, b.cols);
        if (cols != b.rows) return result;
        Matrix bt = b.Transpose();
        for (int i = 0; i < rows; ++i) {
            Node* rowA = header->rowLink;
            while (rowA != header && rowA->row < i) rowA = rowA->rowLink;
            if (rowA == header || rowA->row > i) continue;
            for (int j = 0; j < b.cols; ++j) {
                Node* rowB = bt.header->rowLink;
                while (rowB != bt.header && rowB->row < j) rowB = rowB->rowLink;
                if (rowB == bt.header || rowB->row > j) continue;
                Node* p = rowA;
                Node* q = rowB;
                int sum = 0;
                while (p != header && p->row == i && q != bt.header && q->row == j) {
                    if (p->col == q->col) {
                        sum += p->value * q->value;
                        p = p->rowLink; q = q->rowLink;
                    }
                    else if (p->col < q->col) p = p->rowLink;
                    else q = q->rowLink;
                }
                if (sum != 0) result.insert(i, j, sum);
            }
        }
        return result;
    }
    int countTerms() const {
        int count = 0;
        for (Node* p = header->rowLink; p != header; p = p->rowLink) ++count;
        return count;
    }
    long long checksum() const {
        long long sum = 0;
        for (Node* p = header->rowLink; p != header; p = p->rowLink)
            sum += static_cast<long long>(p->value) * (1 + p->row + p->col);
        return sum;
    }
};

struct Term { int r, c, v; };

// 先洗牌所有位置，確保產生的 nnz 個座標互不重複。
vector<Term> generateTerms(int n, int nnz, unsigned int seed) {
    mt19937 rng(seed);
    vector<int> positions(n * n);
    iota(positions.begin(), positions.end(), 0);
    shuffle(positions.begin(), positions.end(), rng);
    uniform_int_distribution<int> valueDist(1, 9);
    vector<Term> terms;
    terms.reserve(nnz);
    for (int i = 0; i < nnz; ++i) {
        int pos = positions[i];
        terms.push_back({ pos / n, pos % n, valueDist(rng) });
    }
    return terms;
}

// 每次計時包含運算、結果檢查與解構；不包含測試資料產生及輸出。
template <typename Func>
double measureMs(Func operation, int repeat, volatile long long& sink) {
    double total = 0.0;
    for (int i = 0; i < repeat; ++i) {
        auto start = Clock::now();
        long long check = 0;
        {
            Matrix result = operation();
            check = result.checksum();
        }
        auto end = Clock::now();
        sink = sink + check;
        total += chrono::duration<double, milli>(end - start).count();
    }
    return total / repeat;
}

int main() {
    struct TestCase { int n, nnz, repeat; };
    const vector<TestCase> cases = {
        {100, 200, 5}, {200, 500, 3}, {300, 1000, 2}, {500, 1500, 1}
    };
    cout << fixed << setprecision(3);
    cout << left << setw(12) << "Size" << setw(10) << "NNZ"
        << setw(10) << "Actual" << setw(14) << "Insert(ms)"
        << setw(14) << "Add(ms)" << setw(14) << "Sub(ms)"
        << setw(14) << "Trans(ms)" << setw(14) << "Mul(ms)" << '\n';
    cout << string(102, '-') << '\n';
    volatile long long sink = 0;
    for (const auto& tc : cases) {
        vector<Term> termsA = generateTerms(tc.n, tc.nnz, 42);
        vector<Term> termsB = generateTerms(tc.n, tc.nnz, 1337);
        Matrix A(tc.n, tc.n), B(tc.n, tc.n);
        for (const Term& t : termsA) A.insert(t.r, t.c, t.v);
        for (const Term& t : termsB) B.insert(t.r, t.c, t.v);

        double tInsert = 0;
        for (int rep = 0; rep < tc.repeat; ++rep) {
            auto start = Clock::now();
            long long check = 0;
            {
                Matrix temp(tc.n, tc.n);
                for (const Term& t : termsA) temp.insert(t.r, t.c, t.v);
                check = temp.countTerms();
            }
            auto end = Clock::now();
            sink = sink + check;
            tInsert += chrono::duration<double, milli>(end - start).count();
        }
        tInsert /= tc.repeat;
        double tAdd = measureMs([&]() { return A + B; }, tc.repeat, sink);
        double tSub = measureMs([&]() { return A - B; }, tc.repeat, sink);
        double tTrans = measureMs([&]() { return A.Transpose(); }, tc.repeat, sink);
        double tMul = measureMs([&]() { return A * B; }, tc.repeat, sink);

        cout << left << setw(12) << (to_string(tc.n) + "x" + to_string(tc.n))
            << setw(10) << tc.nnz << setw(10) << A.countTerms()
            << setw(14) << tInsert << setw(14) << tAdd
            << setw(14) << tSub << setw(14) << tTrans << setw(14) << tMul << '\n';
    }
    cout << "Checksum: " << sink << '\n';
    return 0;
}

```
### 效能量測結果

| 矩陣大小 (Size) | 非零項數 (NNZ) | 實際非零項數 (Actual) | Insert (ms) | Add (ms) | Sub (ms) | Transpose (ms) | Multiply (ms) |
| :---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 100 × 100 | 200 | 200 | 0.075 | 0.527 | 0.538 | 0.219 | 2.825 |
| 200 × 200 | 500 | 500 | 0.259 | 3.079 | 3.071 | 0.968 | 24.008 |
| 300 × 300 | 1000 | 1000 | 1.003 | 15.871 | 17.591 | 6.733 | 169.043 |
| 500 × 500 | 1500 | 1500 | 3.238 | 48.110 | 46.604 | 13.720 | 729.598 |

**Checksum：** `153570144`
以上數據為實際執行測試程式所得到的結果。

---
### 效能觀察
- **Insert**：節點越多，搜尋插入位置越花時間。
- **Add / Sub**：兩者演算法相近，執行時間也大致接近。
- **Transpose**：每一欄都重新走訪串列，矩陣變大時耗時增加。
- **Multiply**：耗時最明顯，500 × 500 時為 729.598 ms，約是加法 48.110 ms 的 **15.17 倍**。

---

## 申論及開發報告

### 1. Node 與雙串列

每個節點記錄一個非零元素。`rowLink` 和 `colLink` 使用同一個節點，卻能提供兩種排序方式，這是本次和上次單一鏈結串列作業最大的不同。

### 2. Header Node

Header 同時存放維度並作為兩條環狀串列的起點與終點。空矩陣時兩個連結都指回自己，走訪時可以統一使用 `current != header` 判斷。

### 3. 記憶體管理

資料節點由兩條串列共用，所以 `clear()` 只沿 `rowLink` 刪除一次。複製建構子與賦值運算子會重新建立節點，避免兩個矩陣共用同一個 Header。

### 4. 矩陣運算

加減法使用雙指標比較座標；乘法先轉置 B，再計算對應列的內積；轉置則依原欄位逐一收集元素，維持結果排序。

---

## 程式限制與未來改進

1. 輸入使用 `>>` 讀取三元組，尚未嚴格做到題目要求的逐行讀取。
2. 目前以 Header 的 `row`、`col` 儲存維度，沒有另外建立獨立的維度節點。
3. 節點以 `delete` 釋放，尚未自行實作 Available-Space List。
4. `insert()` 每次從 Header 搜尋，未來可改善串接方式以提高效率。
5. `int` 運算可能溢位，且特殊記憶體配置錯誤尚未處理。

---

## 心得討論

這次和上次 Polynomial 作業最大的不同，是同一個節點要同時維護 `rowLink` 和 `colLink` 兩條串列。我也更了解為什麼刪除節點時只能沿一條串列處理，以及深層複製的重要性。

原本以為加減法只要用雙指標走訪就會很快，但實測後發現 `insert()` 重新搜尋位置也會增加成本。這次除了練習矩陣運算，也讓我更注意資料結構設計與實際效能之間的關係。


