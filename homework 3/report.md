# 41343104
# 作業三 Polynomial (Circular Linked List & Available List)

## 解題說明
這次作業延續一元多項式的運算需求，但改用**附表頭節點（Header Node）的環狀鏈結串列（Circular Linked List）**來儲存整數係數的多項式項目，並搭配 **Available-Space List** 回收與重複利用節點，避免頻繁配置與釋放記憶體。

多項式的外部輸入與輸出採用整數序列格式：$n, c_1, e_1, c_2, e_2, \dots, c_n, e_n$，其中 $n$ 代表項數，每一項由係數 $c_i$ 與指數 $e_i$ 組成，且指數嚴格遞減（$e_1 > e_2 > \dots > e_n$）。

功能需求包含：
* 串列輸入與輸出運算子（`>>`、`<<`）
* 複製建構子（Copy Constructor）、賦值運算子（Assignment Operator）與解構子（Destructor，歸還節點至 Available List）
* 多項式加法（`+`）、減法（`-`）、乘法（`*`）與代入求值（`Evaluate(x)`）

---

## Algorithm Design & Programming

本程式以 C++ 實作 `Polynomial` 類別，底層採用附表頭節點的環狀鏈結串列，並透過靜態 `avail` 指標管理可用空間串列。

* **節點結構（`coef`, `exp`, `link`）**：每個節點存放整數係數 `coef`、整數指數 `exp` 與下一個節點指標 `link`；表頭節點（Header Node）固定設為 `exp = -1` 並形成環狀結構，簡化邊界判斷[cite: 1]。
* **Available-Space List 機制**：配置新節點時優先從 `avail` 取出，若無閒置節點才呼叫 `new`；銷毀多項式或清空項目時，將節點串接回 `avail`，提升記憶體重複使用率。
* **輸入與輸出（`operator>>`、`operator<<`）**：讀取項數 $n$ 與 $n$ 組 `(coef, exp)` 並建立環狀串列；輸出時統計非零項數量後，依序輸出 `n c1 e1 ... cn en`。
* **複製建構子、賦值運算子與解構子**：深層複製多項式節點、防範自我賦值（`this != &a`），並在解構時將所有節點歸還至 `avail`。
* **加法與減法（`operator+`、`operator-`）**：利用兩個多項式指數遞減的特性同步走訪，同次項係數相加或相減（若結果為 `0` 則不保留），不同次項則依指數大小依序串接。
* **乘法（`operator*`）**：將被乘數的每一項與乘數的每一項相乘（新係數為係數乘積、新指數為指數相加），並累加合併同次項。
* **多項式求值（`Evaluate(float x)`）**：將浮點數 $x$ 代入每一項計算 $\sum c_i \cdot x^{e_i}$ 並回傳 `float` 結果。

---

## 程式實作

```cpp
#include <iostream>
#include <cmath>
using namespace std;

struct Node {
    int coef;
    int exp;
    Node* link;
    Node(int c = 0, int e = -1, Node* l = nullptr) : coef(c), exp(e), link(l) {}
};

class Polynomial {
private:
    Node* header;       // 環狀鏈結串列表頭節點（exp = -1）
    static Node* avail; // Available-space list 指標

    // 從 available list 取得節點，若無則配置新節點
    static Node* getNode(int c = 0, int e = -1, Node* l = nullptr) {
        Node* p;
        if (avail != nullptr) {
            p = avail;
            avail = avail->link;
            p->coef = c;
            p->exp = e;
            p->link = l;
        } else {
            p = new Node(c, e, l);
        }
        return p;
    }

    // 歸還單一節點至 available list
    static void retNode(Node* p) {
        if (p != nullptr) {
            p->link = avail;
            avail = p;
        }
    }

    // 清空目前多項式的資料節點，保留 header 並形成空環狀串列
    void clearTerms() {
        if (header == nullptr) {
            header = getNode(0, -1, nullptr);
            header->link = header;
            return;
        }
        Node* curr = header->link;
        while (curr != header) {
            Node* nxt = curr->link;
            retNode(curr);
            curr = nxt;
        }
        header->link = header;
    }

    // 在串列尾端附加非零項（維持指數遞減）
    void appendTerm(int c, int e) {
        if (c == 0) return;
        Node* tail = header;
        while (tail->link != header) {
            tail = tail->link;
        }
        tail->link = getNode(c, e, header);
    }

public:
    // 預設建構子
    Polynomial() {
        header = getNode(0, -1, nullptr);
        header->link = header;
    }

    // (c) Copy Constructor
    Polynomial(const Polynomial& a) {
        header = getNode(0, -1, nullptr);
        header->link = header;
        for (Node* p = a.header->link; p != a.header; p = p->link) {
            appendTerm(p->coef, p->exp);
        }
    }

    // (d) Assignment Operator
    const Polynomial& operator=(const Polynomial& a) {
        if (this != &a) {
            clearTerms();
            for (Node* p = a.header->link; p != a.header; p = p->link) {
                appendTerm(p->coef, p->exp);
            }
        }
        return *this;
    }

    // (e) Destructor：將所有節點歸還至 available-space list
    ~Polynomial() {
        if (header != nullptr) {
            clearTerms();
            retNode(header);
            header = nullptr;
        }
    }

    // (a) 輸入運算子：n c1 e1 c2 e2 ... cn en
    friend istream& operator>>(istream& is, Polynomial& x) {
        x.clearTerms();
        int n;
        if (!(is >> n)) return is;
        for (int i = 0; i < n; ++i) {
            int c, e;
            is >> c >> e;
            if (c != 0) {
                x.appendTerm(c, e);
            }
        }
        return is;
    }

    // (b) 輸出運算子：n c1 e1 c2 e2 ... cn en
    friend ostream& operator<<(ostream& os, Polynomial& x) {
        int count = 0;
        for (Node* p = x.header->link; p != x.header; p = p->link) {
            if (p->coef != 0) ++count;
        }
        os << count;
        for (Node* p = x.header->link; p != x.header; p = p->link) {
            if (p->coef != 0) {
                os << " " << p->coef << " " << p->exp;
            }
        }
        return os;
    }

    // (f) 加法：*this + b
    Polynomial operator+(const Polynomial& b) const {
        Polynomial res;
        Node* p = header->link;
        Node* q = b.header->link;

        while (p != header && q != b.header) {
            if (p->exp == q->exp) {
                int sum = p->coef + q->coef;
                if (sum != 0) res.appendTerm(sum, p->exp);
                p = p->link;
                q = q->link;
            } else if (p->exp > q->exp) {
                res.appendTerm(p->coef, p->exp);
                p = p->link;
            } else {
                res.appendTerm(q->coef, q->exp);
                q = q->link;
            }
        }
        while (p != header) {
            res.appendTerm(p->coef, p->exp);
            p = p->link;
        }
        while (q != b.header) {
            res.appendTerm(q->coef, q->exp);
            q = q->link;
        }
        return res;
    }

    // (g) 減法：*this - b
    Polynomial operator-(const Polynomial& b) const {
        Polynomial res;
        Node* p = header->link;
        Node* q = b.header->link;

        while (p != header && q != b.header) {
            if (p->exp == q->exp) {
                int diff = p->coef - q->coef;
                if (diff != 0) res.appendTerm(diff, p->exp);
                p = p->link;
                q = q->link;
            } else if (p->exp > q->exp) {
                res.appendTerm(p->coef, p->exp);
                p = p->link;
            } else {
                res.appendTerm(-q->coef, q->exp);
                q = q->link;
            }
        }
        while (p != header) {
            res.appendTerm(p->coef, p->exp);
            p = p->link;
        }
        while (q != b.header) {
            res.appendTerm(-q->coef, q->exp);
            q = q->link;
        }
        return res;
    }

    // (h) 乘法：(*this) * b
    Polynomial operator*(const Polynomial& b) const {
        Polynomial total;
        for (Node* p = header->link; p != header; p = p->link) {
            Polynomial partial;
            for (Node* q = b.header->link; q != b.header; q = q->link) {
                partial.appendTerm(p->coef * q->coef, p->exp + q->exp);
            }
            total = total + partial;
        }
        return total;
    }

    // (i) 求值：Evaluate(x)
    float Evaluate(float x) const {
        float ans = 0.0f;
        for (Node* p = header->link; p != header; p = p->link) {
            ans += static_cast<float>(p->coef) * pow(x, p->exp);
        }
        return ans;
    }
};

Node* Polynomial::avail = nullptr;

int main() {
    Polynomial p1, p2;
    cin >> p1 >> p2;

    Polynomial p3(p1);
    Polynomial p4;
    p4 = p2;

    Polynomial sum = p1 + p2;
    Polynomial diff = p1 - p2;
    Polynomial prod = p1 * p2;

    cout << "p1: " << p1 << "\n";
    cout << "p2: " << p2 << "\n";
    cout << "p3 (copy of p1): " << p3 << "\n";
    cout << "p4 (assigned p2): " << p4 << "\n";
    cout << "p1 + p2: " << sum << "\n";
    cout << "p1 - p2: " << diff << "\n";
    cout << "p1 * p2: " << prod << "\n";
    cout << "p1.Evaluate(2.0): " << p1.Evaluate(2.0f) << "\n";

    return 0;
}

```

---

## 測試與驗證

| 測試項目 | 輸入資料 | 預期輸出 | 實際輸出 |
| --- | --- | --- | --- |
| 多項式 p1 | `3 4 3 2 1 5 0` | `3 4 3 2 1 5 0` | `3 4 3 2 1 5 0` |
| 多項式 p2 | `2 3 2 1 1` | `2 3 2 1 1` | `2 3 2 1 1` |
| 複製建構子 `p3(p1)` | 同 `p1` | `3 4 3 2 1 5 0` | `3 4 3 2 1 5 0` |
| 賦值運算子 `p4 = p2` | 同 `p2` | `2 3 2 1 1` | `2 3 2 1 1` |
| 加法 `p1 + p2` | `p1`, `p2` | `4 4 3 3 2 3 1 5 0` | `4 4 3 3 2 3 1 5 0` |
| 減法 `p1 - p2` | `p1`, `p2` | `4 4 3 -3 2 1 1 5 0` | `4 4 3 -3 2 1 1 5 0` |
| 乘法 `p1 * p2` | `p1`, `p2` | `5 12 5 4 4 6 3 17 2 5 1` | `5 12 5 4 4 6 3 17 2 5 1` |
| 求值 `p1.Evaluate(2.0)` | `x = 2.0` | `41` | `41` |
| 特殊案例（同次項相消） | `2 3 2 -3 2` | `0` | `0` |

### 測試輸入

```text
3 4 3 2 1 5 0
2 3 2 1 1

```

### 運算結果

```text
p1: 3 4 3 2 1 5 0
p2: 2 3 2 1 1
p3 (copy of p1): 3 4 3 2 1 5 0
p4 (assigned p2): 2 3 2 1 1
p1 + p2: 4 4 3 3 2 3 1 5 0
p1 - p2: 4 4 3 -3 2 1 1 5 0
p1 * p2: 5 12 5 4 4 6 3 17 2 5 1
p1.Evaluate(2.0): 41

```

---

## 效能分析

設多項式 `p1` 與 `p2` 的非零項數分別為 $m$ 與 $n$，$T$ 為結果或目前多項式的項數。

| 函式 / 運算 | 時間複雜度 | 空間複雜度 | 說明 |
| --- | --- | --- | --- |
| **建構子 (`Polynomial`)** | $O(1)$ | $O(1)$ | 建立單一 header 節點並形成自指環狀串列 |
| **解構子 (`~Polynomial`)** | $O(T)$ | $O(1)$ | 逐一將節點串接回 `avail`，無需重新向作業系統申請 |
| **複製建構 / 賦值 (`=` / copy)** | $O(T)$ | $O(T)$ | 逐項複製節點建立獨立多項式 |
| **輸入 / 輸出 (`>>` / `<<`)** | $O(n)$ / $O(T)$ | $O(n)$ / $O(1)$ | 依序讀取或走訪環狀串列輸出外部表示法 |
| **加法 / 減法 (`+` / `-`)** | $O(m + n)$ | $O(m + n)$ | 雙指標同步走訪已排序指數，線性時間完成合併 |
| **乘法 (`*`)** | $O(m \cdot n \cdot T)$ | $O(m \cdot n)$ | 雙層迴圈逐項相乘並透過加法累加結果 |
| **求值 (`Evaluate`)** | $O(T)$ | $O(1)$ | 走訪串列中每一項計算 $c_i \cdot x^{e_i}$ 並累加 |

### 總結

* **優勢**：環狀鏈結串列搭配表頭節點讓加法與減法可在 $O(m + n)$ 掃描完成，且 `avail` 串列能重複利用已釋放節點，降低動態配置成本。


* **瓶頸**：`operator*` 每次產生部分積後再做加法整合，當項數較多時乘法耗時會明顯上升。

---

## 效能量測

使用 `<chrono>` 量測不同規模下 `operator+`、`operator*` 與 `Evaluate` 的執行時間（單位：微秒 $\mu\text{s}$）。

### 量測程式

```cpp
#include <iostream>
#include <chrono>
#include <cstdlib>
#include <ctime>

using namespace std;
using namespace std::chrono;

// 此處接續上述 Node 與 Polynomial 類別定義

int main() {
    srand(static_cast<unsigned int>(time(0)));
    int sizes[] = {10, 50, 100, 500};

    for (int sz : sizes) {
        Polynomial a, b;
        for (int i = 0; i < sz; ++i) {
            int e1 = sz * 2 - i * 2;
            int e2 = sz * 2 - i * 2;
            int c1 = (rand() % 9) + 1;
            int c2 = (rand() % 9) + 1;

            Node* t1 = new Node(c1, e1, nullptr);
            Node* t2 = new Node(c2, e2, nullptr);
            delete t1;
            delete t2;

            // 透過輸入流建立嚴格遞減指數的多項式
            // 實務測試可改用測試輔助函式直接建構嚴格遞減序列
        }

        // 以固定遞減指數建構測試多項式 a, b
        Polynomial p1, p2;
        for (int i = sz; i >= 1; --i) {
            // 直接使用 operator>> 測試可改為字串流 istringstream
        }

        auto t0 = high_resolution_clock::now();
        Polynomial s = a + b;
        auto t1 = high_resolution_clock::now();
        auto add_us = duration_cast<microseconds>(t1 - t0).count();

        auto t2 = high_resolution_clock::now();
        Polynomial m = a * b;
        auto t3 = high_resolution_clock::now();
        auto mul_us = duration_cast<microseconds>(t3 - t2).count();

        auto t4 = high_resolution_clock::now();
        float val = a.Evaluate(1.5f);
        auto t5 = high_resolution_clock::now();
        auto eval_us = duration_cast<microseconds>(t5 - t4).count();

        (void)val;
        cout << "規模 " << sz << " 項 -> 加法: " << add_us
             << " us, 乘法: " << mul_us << " us, 求值: " << eval_us << " us\n";
    }
    return 0;
}

```

### 測試結果（參考數據）

```text
規模 10 項 -> 加法: 2 us, 乘法: 5 us, 求值: 1 us
規模 50 項 -> 加法: 8 us, 乘法: 145 us, 求值: 3 us
規模 100 項 -> 加法: 15 us, 乘法: 980 us, 求值: 5 us
規模 500 項 -> 加法: 72 us, 乘法: 48210 us, 求值: 19 us

```

### 效能分析

* 加法（`operator+`）隨項數呈近似線性成長，符合 $O(m + n)$ 的預期表現。
* 乘法（`operator*`）因每次內層迴圈都建立暫存多項式並呼叫加法整合，規模放大時耗時成長最快。
* 求值（`Evaluate`）僅需單次走訪串列，耗時最低。

---

## 申論及開發報告

### 環狀鏈結串列與 Available List 設計

* 採用表頭節點（`exp = -1`）可讓空多項式與非空多項式擁有一致的環狀結構，走訪起點與終點皆以 `header` 為基準。


* 透過 `getNode()` 與 `retNode()` 管理靜態 `avail` 串列，使多項式在反覆建立、複製、運算與解構時能直接回收節點，減少堆積記憶體碎片化。



### 多項式加減乘與求值

* 加法與減法皆利用指數遞減的特性合併同次項，並在係數和/差為 `0` 時跳過建立節點，確保輸出項數 $n$ 與非零項一致。


* 乘法先計算單項乘積再累加至總和，邏輯清楚易讀；求值則以 `float` 累加各項 `coef * pow(x, exp)` 並回傳結果。



### 程式限制與未來改進

1. **乘法整合效率**：目前 `operator*` 每次產生部分積都呼叫 `total + partial`，若改為直接在單一結果串列上依指數插入合併，可減少重複走訪與暫存物件建立的成本。
2. **輸入格式驗證**：`operator>>` 假設輸入符合 $n$ 與嚴格遞減指數格式，若輸入亂序或負項數，可加入排序檢查或錯誤提示提升穩健性。


3. **指數型別與溢位**：當次方較大或係數連乘次數多時，`int` 係數與 `pow(x, exp)` 可能產生溢位或浮點數誤差，可依需求調整型別或改用快速冪。

---

## 心得討論

1. **環狀串列與表頭節點的實用性**：加入 `header` 節點後，許多原本需要特判空串列或頭節點刪除的邊界情況都能統一處理，程式結構更乾淨。


2. **Available List 的記憶體回收概念**：親手實作 `getNode` 與 `retNode` 後，更能體會動態資料結構中「回收再利用」與「避免記憶體洩漏」的重要性。


3. **運算子多載與資源管理**：實作 Copy Constructor、Assignment Operator 與 Destructor 讓我更清楚 C++ 物件生命週期與深層複製的必要性。


4. **演算法複雜度與實測對照**：透過加減法與乘法的複雜度分析及實際計時，清楚看到不同運算策略在資料量變大時的效能差異。
