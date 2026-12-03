# 41443104
# 作業三 Polynomial (Circular Linked List & Available List)

## 解題說明
這次作業一樣是在處理一元多項式，不過跟之前不一樣，這次改用**附表頭節點**（Header Node）的環狀鏈結串列（Circular Linked List）來存整數係數的多項式，還會搭配 **Available-Space List** 把不用的節點回收重複利用，不用一直重新向系統要空間跟釋放記憶體。

就像平常逛街拿購物籃，用完放回籃架讓下一個人直接拿來用，不用每次都重新做一個新籃子；節點回收也是這個道理，能少做很多重複的記憶體配置跟釋放。

要寫的函式有：
* 輸入跟輸出運算子（`operator>>`、`operator<<`）
* 複製建構子（`Copy Constructor`）
* 賦值運算子（`Assignment Operator`）跟解構子（`Destructor`，把節點還給 Available List）
* 加法（`operator+`）、減法（`operator-`）、乘法（`operator*`）跟代入算值（`Evaluate(float x)`）

功能：
1. 加法（`+`）、減法（`-`）、乘法（`*`）
2. 代入某個 `x` 值算結果（`Evaluate`）
3. 動態輸入多項式
4. 用鏈結串列管每一項，順便回收節點提高效率

---

## Algorithm Design & Programming

我用 C++ 寫了一個 `Polynomial` 類別，底層是用附表頭節點的環狀鏈結串列，再用一個靜態的 `avail` 指標來管可用空間串列。
* **節點結構（`Term` 與 `Node`）**
  * `Term` 放整數係數 `coef` 跟整數指數 `exp`；`Node` 則把 `Term` 包在 `data` 裡，再加上指向下一個節點的 `link` 指標。
  * 表頭節點（Header Node）固定設成 `exp = -1` 並連成一個圈，就像圓桌聚餐有個固定的起點標記，不管多項式是不是空的，走訪時的起點跟終點判斷都可以用同一套規則。
* **Available-Space List 機制**
  * 要拿新節點時，先看 `avail` 裡有沒有閒置的可以拿來用，真的沒有才呼叫 `new`；清空或解構多項式時，就把節點接回 `avail`，減少一直新增跟刪除的花費。
* **輸入與輸出（`operator>>`、`operator<<`）**
  * 讀進來時先拿項數 $n$，再依序讀 $n$ 組 `(coef, exp)` 串成環狀串列（係數是 `0` 的就跳過）；輸出的時候先算有幾項非零項，再照順序印出。
* **複製建構子、賦值運算子與解構子**
  * 複製的時候把節點一份一份建出來，做 `=` 指派時先擋掉自己指定給自己（`this != &a`），解構的時候則把所有節點（包含 `header`）都還給 `avail`。
* **加法與減法（`operator+`、`operator-`）**
  * 因為指數是由大到小排好的，用兩個指標一起往前走，遇到同次方就把係數加起來或減起來（算完變 `0` 就不建節點），次方不一樣的就照大小順序接過去；減法遇到 `b` 這邊指數較大時，係數會取負號後再接進結果。
* **乘法（`operator*`）**
  * 用兩層迴圈把每一項互相相乘（係數相乘、指數相加），乘出來先放進暫存的 `temp` 多項式，再累加合併到 `total`。
* **多項式求值（`Evaluate(float x)`）**
  * 把  $x$ 帶進每一項計算，最後把結果加總回傳。

---

## 程式實作

```cpp
#include <iostream>
#include <cmath>
using namespace std;
// 資料結構
struct Term
{
    int coef; // 係數
    int exp; // 指數
    Term(int c = 0, int e = -1) : coef(c), exp(e) {}
};
// 環狀鏈結串列節點_放一項資料 (data) 與指向下一筆的指標 (link)
struct Node#include <iostream>
#include <cmath>
using namespace std;
// 資料結構
struct Term
{
    int coef; // 係數
    int exp; // 指數
    Term(int c = 0, int e = -1) : coef(c), exp(e) {}
};
// 環狀鏈結串列節點_放一項資料 (data) 與指向下一筆的指標 (link)
struct Node
{
    Term data;
    Node* link;
    Node(int c = 0, int e = -1, Node* l = nullptr) : data(c, e), link(l) {}
};

class Polynomial
{
private:
    Node* header;          // 環狀鏈結串列的表頭節點（exp = -1）
    static Node* avail;    // Available-space list 指標

    // 從 available list 取得節點，若無則配置新節點
    static Node* getNode(int c = 0, int e = -1, Node* l = nullptr)
    {
        Node* n;
        if (avail != nullptr)
        {
            n = avail;              // 拿出 avail 最前面的節點
            avail = avail->link;    // avail 往後移一格
            n->data = Term(c, e);   // 把新的係數與指數覆蓋上去
            n->link = l;            // 重新設定下一個指標
        }
        else
        {
            n = new Node(c, e, l);  // 沒有可回收節點時才向系統要新記憶體
        }
        return n;
    }

    // 把單一節點丟回 available list 前端，等下次重複利用
    static void retNode(Node* p)
    {
        if (p != nullptr)
        {
            p->link = avail;
            avail = p;
        }
    }

    // 清空目前多項式的資料節點（保留 header），把拆下來的節點都還給 avail
    void clearTerms()
    {
        if (header == nullptr)
        {
            header = getNode(0, -1, nullptr);
            header->link = header;
            return;
        }
        Node* curr = header->link;      // 從第一個真正的多項式項目開始走
        while (curr != header)          // 走回 header 代表整圈走完
        {
            Node* nxt = curr->link;     // 先記住下一個節點，避免回收後找不到
            retNode(curr);              // 歸還目前節點到 avail
            curr = nxt;
        }
        header->link = header;          // 重設為只有 header 的空環狀串列
    }

    void appendTerm(int c, int e)
    {
        if (c == 0)
        {
            return;
        }
        Node* prev = header;
        Node* curr = header->link;
        // 找到插入位置(由大次方排到小次方)
        while (curr != header && curr->data.exp > e)
        {
            prev = curr;
            curr = curr->link;
        }
        // 同次方直接合併
        if (curr != header && curr->data.exp == e)
        {
            curr->data.coef += c;

            if (curr->data.coef == 0)
            {
                prev->link = curr->link;
                retNode(curr);
            }
            return;
        }
        Node* newNode = getNode(c, e, curr);
        prev->link = newNode;
    }
public:
    // 預設建構子_建立只有 header 的空環狀串列
    Polynomial()
    {
        header = getNode(0, -1, nullptr);
        header->link = header;
    }

    //  複製建構子_深層複製多項式 a 的所有項目到 *this
    Polynomial(const Polynomial& a)
    {
        header = getNode(0, -1, nullptr);
        header->link = header;
        for (Node* p = a.header->link; p != a.header; p = p->link)
        {
            appendTerm(p->data.coef, p->data.exp);
        }
    }

    //  賦值運算子_把多項式 a 的內容指定給 *this
    const Polynomial& operator=(const Polynomial& a)
    {
        if (this != &a)     // 避開自己指定給自己（例如 p1 = p1）造成資料被清空
        {
            clearTerms();   // 先清空原本的項目，把舊節點還給 avail
            for (Node* p = a.header->link; p != a.header; p = p->link)
            {
                appendTerm(p->data.coef, p->data.exp);
            }
        }
        return *this;
    }

    //  解構子_物件結束生命週期時，將所有節點歸還至 avail
    ~Polynomial() {
        if (header != nullptr) {
            clearTerms();
            retNode(header);
            header = nullptr;
        }
    }

    //  輸入運算子_依「n c1 e1 c2 e2 ... cn en」格式讀入多項式並轉成環狀串列
    friend istream& operator>>(istream& is, Polynomial& x)
    {
        x.clearTerms();     // 讀入前先清空原本的內容
        int n;
        if (!(is >> n)) return is;
        for (int i = 0; i < n; ++i)
        {
            int c, e;
            is >> c >> e;
            if (c != 0)         // 忽略係數為 0 的項
            {
                x.appendTerm(c, e);
            }
        }
        return is;
    }

    //  輸出運算子_將環狀串列轉回「n c1 e1 ... cn en」外部表示法輸出
    friend ostream& operator<<(ostream& os, const Polynomial& x)
    {
        int count = 0;  // 先計算非零項總數
        for (Node* p = x.header->link; p != x.header; p = p->link)
        {
            if (p->data.coef != 0) ++count;
        }
        os << count;    // 輸出項數 n
        for (Node* p = x.header->link; p != x.header; p = p->link)
        {
            if (p->data.coef != 0)  // 依序輸出每一項的係數與指數
            {
                os << " " << p->data.coef << " " << p->data.exp;
            }
        }
        return os;
    }

    //  加法
    Polynomial operator+(const Polynomial& b) const
    {
        Polynomial result;
        Node* p = header->link;         // 指向 *this 的第一項
        Node* q = b.header->link;       // 指向 b 的第一項

        // 因為指數是遞減排列，用雙指標同步比對次方大小
        while (p != header && q != b.header)
        {
            if (p->data.exp == q->data.exp)
            {
                int sum = p->data.coef + q->data.coef;
                if (sum != 0)   // 相加後不為 0 才加入結果
                {
                    result.appendTerm(sum, p->data.exp);
                }
                p = p->link;
                q = q->link;
            }
            else if (p->data.exp > q->data.exp)
            {
                result.appendTerm(p->data.coef, p->data.exp);
                p = p->link;
            }
            else {
                result.appendTerm(q->data.coef, q->data.exp);
                q = q->link;
            }
        }
        // 將 *this 或 b 剩下還沒走完的項目接進 result
        while (p != header)
        {
            result.appendTerm(p->data.coef, p->data.exp);
            p = p->link;
        }
        while (q != b.header)
        {
            result.appendTerm(q->data.coef, q->data.exp);
            q = q->link;
        }
        return result;
    }

    //  減法
    Polynomial operator-(const Polynomial& b) const
    {
        Polynomial result;
        Node* p = header->link;
        Node* q = b.header->link;

        while (p != header && q != b.header)
        {
            if (p->data.exp == q->data.exp)
            {
                int diff = p->data.coef - q->data.coef;
                if (diff != 0)  // 相減後不為 0 才加入結果
                {
                    result.appendTerm(diff, p->data.exp);
                }
                p = p->link;
                q = q->link;
            }
            else if (p->data.exp > q->data.exp)
            {

                result.appendTerm(p->data.coef, p->data.exp);
                p = p->link;
            }
            else
            {
                // 算的是 *this - b，且 b 這項的次方較大，所以係數要加負號後放進結果
                result.appendTerm(-q->data.coef, q->data.exp);
                q = q->link;
            }
        }
        while (p != header)
        {
            result.appendTerm(p->data.coef, p->data.exp);
            p = p->link;
        }
        while (q != b.header)
        {
            result.appendTerm(-q->data.coef, q->data.exp);
            q = q->link;
        }
        return result;
    }

    //  乘法
    Polynomial operator*(const Polynomial& b) const
    {
        Polynomial total;
        for (Node* p = header->link; p != header; p = p->link)
        {
            Polynomial temp;        // 存放目前這一項乘上整個 b 的部分積
            for (Node* q = b.header->link; q != b.header; q = q->link)
            {
                temp.appendTerm(p->data.coef * q->data.coef, p->data.exp + q->data.exp);
            }
            total = total + temp;       // 累加並合併同次項到 total
        }
        return total;
    }

    //  代入求值_在 x 處計算多項式的值
    float Evaluate(float x) const
    {
        float sum = 0.0f;
        for (Node* p = header->link; p != header; p = p->link)
        {
            sum += static_cast<float>(p->data.coef) * pow(x, p->data.exp);
        }
        return sum;
    }
    // 輸出
    void PrintMath() const
    {
        if (header->link == header)
        {
            cout << "0";
            return;
        }

        bool first = true;
        for (Node* p = header->link;
            p != header;
            p = p->link)
        {
            int c = p->data.coef;
            int e = p->data.exp;

            if (!first)
            {
                if (c >= 0)
                    cout << " + ";
                else
                {
                    cout << " - ";
                    c = -c;
                }
            }
            else
            {
                if (c < 0)
                {
                    cout << "-";
                    c = -c;
                }
            }

            if (e == 0)
            {
                cout << c;
            }
            else if (e == 1)
            {
                if (c == 1)
                {
                    cout << "x";
                }
                else
                {
                    cout << c << "x";
                }
            }
            else
            {
                if (c == 1)
                {
                    cout << "x^" << e;
                }
                else
                {
                    cout << c << "x^" << e;
                }
            }
            first = false;
        }
    }
};
// 初始化靜態成員指標 avail
Node* Polynomial::avail = nullptr;
int main()
{
    Polynomial A, B;
    float x;
    cout << "輸入多項式 A(項數 係數1 指數1 係數2 指數2 ...):\n";
    cin >> A;
    cout << "輸入多項式 B(項數 係數1 指數1 係數2 指數2 ...):\n";
    cin >> B;
    cout << "輸入 x 的值 : ";
    cin >> x;
    Polynomial copyA(A);
    Polynomial assignB;
    assignB = B;
    cout << "\n--- 運算結果 ---\n";
    cout << "A = ";
    A.PrintMath();
    cout << endl;
    cout << "B = ";
    B.PrintMath();
    cout << endl;
    cout << "copyA = ";
    copyA.PrintMath();
    cout << endl;
    cout << "assignB = ";
    assignB.PrintMath();
    cout << endl;
    Polynomial add = A + B;
    cout << "A + B = ";
    add.PrintMath();
    cout << endl;
    Polynomial sub = A - B;
    cout << "A - B = ";
    sub.PrintMath();
    cout << endl;
    Polynomial mul = A * B;
    cout << "A * B = ";
    mul.PrintMath();
    cout << endl;
    cout << "A(" << x << ") = "<< A.Evaluate(x)<< endl;
    cout << "B(" << x << ") = " << B.Evaluate(x)<< endl;
    return 0;
}

{
    Term data;
    Node* link;
    Node(int c = 0, int e = -1, Node* l = nullptr) : data(c, e), link(l) {}
};

class Polynomial 
{
private:
    Node* header;          // 環狀鏈結串列的表頭節點（exp = -1）
    static Node* avail;    // Available-space list 指標

    // 從 available list 取得節點，若無則配置新節點
    static Node* getNode(int c = 0, int e = -1, Node* l = nullptr)
    {
        Node* n;
        if (avail != nullptr)
        {
            n = avail;              // 拿出 avail 最前面的節點
            avail = avail->link;    // avail 往後移一格
            n->data = Term(c, e);   // 把新的係數與指數覆蓋上去
            n->link = l;            // 重新設定下一個指標
        }
        else
        {
            n = new Node(c, e, l);  // 沒有可回收節點時才向系統要新記憶體
        }
        return n;
    }

    // 把單一節點丟回 available list 前端，等下次重複利用
    static void retNode(Node* p) 
    {
        if (p != nullptr) 
        {
            p->link = avail;
            avail = p;
        }
    }

    // 清空目前多項式的資料節點（保留 header），把拆下來的節點都還給 avail
    void clearTerms()
    {
        if (header == nullptr)
        {
            header = getNode(0, -1, nullptr);
            header->link = header;
            return;
        }
        Node* curr = header->link;      // 從第一個真正的多項式項目開始走
        while (curr != header)          // 走回 header 代表整圈走完
        {
            Node* nxt = curr->link;     // 先記住下一個節點，避免回收後找不到
            retNode(curr);              // 歸還目前節點到 avail
            curr = nxt;
        }
        header->link = header;          // 重設為只有 header 的空環狀串列
    }

    // 在串列尾端附加新項
    void appendTerm(int c, int e) 
    {
        if (c == 0) return;             // 係數為 0 不建立節點
        Node* last = header;            // 找到最後一個節點（下一個指回 header 的那顆）
        while (last->link != header) 
        {
            last = last->link;
        }
        Node* newNode = getNode(c, e, header);      // 新節點的 link 指回 header 維持環狀
        last->link = newNode;
    }

public:
    // 預設建構子_建立只有 header 的空環狀串列
    Polynomial() 
    {
        header = getNode(0, -1, nullptr);
        header->link = header;
    }

    //  複製建構子_深層複製多項式 a 的所有項目到 *this
    Polynomial(const Polynomial& a) 
    {
        header = getNode(0, -1, nullptr);
        header->link = header;
        for (Node* p = a.header->link; p != a.header; p = p->link) 
        {
            appendTerm(p->data.coef, p->data.exp);
        }
    }

    //  賦值運算子_把多項式 a 的內容指定給 *this
    const Polynomial& operator=(const Polynomial& a)
    {
        if (this != &a)     // 避開自己指定給自己（例如 p1 = p1）造成資料被清空
        {
            clearTerms();   // 先清空原本的項目，把舊節點還給 avail
            for (Node* p = a.header->link; p != a.header; p = p->link) 
            {
                appendTerm(p->data.coef, p->data.exp);
            }
        }
        return *this;
    }

    //  解構子_物件結束生命週期時，將所有節點歸還至 avail
    ~Polynomial() {
        if (header != nullptr) {
            clearTerms();
            retNode(header);
            header = nullptr;
        }
    }

    //  輸入運算子_依「n c1 e1 c2 e2 ... cn en」格式讀入多項式並轉成環狀串列
    friend istream& operator>>(istream& is, Polynomial& x)
    {
        x.clearTerms();     // 讀入前先清空原本的內容
        int n;
        if (!(is >> n)) return is;
        for (int i = 0; i < n; ++i)
        {
            int c, e;
            is >> c >> e;
            if (c != 0)         // 忽略係數為 0 的項
            {
                x.appendTerm(c, e);
            }
        }
        return is;
    }

    //  輸出運算子_將環狀串列轉回「n c1 e1 ... cn en」外部表示法輸出
    friend ostream& operator<<(ostream& os, const Polynomial& x)
    {
        int count = 0;  // 先計算非零項總數
        for (Node* p = x.header->link; p != x.header; p = p->link) 
        {
            if (p->data.coef != 0) ++count;
        }
        os << count;    // 輸出項數 n
        for (Node* p = x.header->link; p != x.header; p = p->link) 
        {
            if (p->data.coef != 0)  // 依序輸出每一項的係數與指數
            {
                os << " " << p->data.coef << " " << p->data.exp;
            }
        }
        return os;
    }

    //  加法
    Polynomial operator+(const Polynomial& b) const 
    {
        Polynomial result;
        Node* p = header->link;         // 指向 *this 的第一項
        Node* q = b.header->link;       // 指向 b 的第一項

        // 因為指數是遞減排列，用雙指標同步比對次方大小
        while (p != header && q != b.header) 
        {
            if (p->data.exp == q->data.exp)
            {
                int sum = p->data.coef + q->data.coef;
                if (sum != 0)   // 相加後不為 0 才加入結果
                {
                    result.appendTerm(sum, p->data.exp);
                }
                p = p->link;
                q = q->link;
            }
            else if (p->data.exp > q->data.exp)
            {
                result.appendTerm(p->data.coef, p->data.exp);
                p = p->link;
            }
            else {
                result.appendTerm(q->data.coef, q->data.exp);
                q = q->link;
            }
        }
        // 將 *this 或 b 剩下還沒走完的項目接進 result
        while (p != header)
        {
            result.appendTerm(p->data.coef, p->data.exp);
            p = p->link;
        }
        while (q != b.header)
        {
            result.appendTerm(q->data.coef, q->data.exp);
            q = q->link;
        }
        return result;
    }

    //  減法
    Polynomial operator-(const Polynomial& b) const 
    {
        Polynomial result;
        Node* p = header->link;
        Node* q = b.header->link;

        while (p != header && q != b.header) 
        {
            if (p->data.exp == q->data.exp) 
            {
                int diff = p->data.coef - q->data.coef;
                if (diff != 0)  // 相減後不為 0 才加入結果
                {
                    result.appendTerm(diff, p->data.exp);
                }
                p = p->link;
                q = q->link;
            }
            else if (p->data.exp > q->data.exp)
            {
                
                result.appendTerm(p->data.coef, p->data.exp);
                p = p->link;
            }
            else 
            {
                result.appendTerm(-q->data.coef, q->data.exp);
                q = q->link;
            }
        }
        while (p != header) 
        {
            result.appendTerm(p->data.coef, p->data.exp);
            p = p->link;
        }
        while (q != b.header) 
        {
            result.appendTerm(-q->data.coef, q->data.exp);
            q = q->link;
        }
        return result;
    }

    //  乘法
    Polynomial operator*(const Polynomial& b) const 
    {
        Polynomial total;
        for (Node* p = header->link; p != header; p = p->link) 
        {
            Polynomial temp;        // 存放目前這一項乘上整個 b 的部分積
            for (Node* q = b.header->link; q != b.header; q = q->link) 
            {
                temp.appendTerm(p->data.coef * q->data.coef, p->data.exp + q->data.exp);
            }
            total = total + temp;       // 累加並合併同次項到 total
        }
        return total;
    }

    //  代入求值_在 x 處計算多項式的值
    float Evaluate(float x) const 
    {
        float sum = 0.0f;
        for (Node* p = header->link; p != header; p = p->link) 
        {
            sum += static_cast<float>(p->data.coef) * pow(x, p->data.exp);
        }
        return sum;
    }
};

// 初始化靜態成員指標 avail
Node* Polynomial::avail = nullptr;

int main()
{
    Polynomial A, B;
    float x;
    cout << "輸入多項式 A：\n";
    cin >> A;
    cout << "輸入多項式 B：\n";
    cin >> B;
    cout << "輸入 x 的值：";
    cin >> x;
    Polynomial copyA(A);
    Polynomial assignB;
    assignB = B;
    cout << "\n--- 運算結果 ---\n";
    cout << "A = " << A << '\n';
    cout << "B = " << B << '\n';
    cout << "copyA  = " << copyA << '\n';
    cout << "assignB  = " << assignB << '\n';
    cout << "A + B = " << (A + B) << '\n';
    cout << "A - B = " << (A - B) << '\n';
    cout << "A * B = " << (A * B) << '\n';
    cout << "A(" << x << ") = " << A.Evaluate(x) << '\n';
    cout << "B(" << x << ") = " << B.Evaluate(x) << '\n';
    return 0;
}

```

---

## 測試與驗證

| 測試項目 | 輸入資料 | 預期輸出 | 實際輸出 |
| --- | --- | --- | --- |
| 多項式 `A` | `3 4 3 2 1 5 0` | `4x^3 + 2x + 5` | `4x^3 + 2x + 5` |
| 多項式 `B` | `2 3 2 1 1` | ` 3x^2 + x` | ` 3x^2 + x` |
| 複製建構子 `copyA(A)` | 同 `A` | ` 4x^3 + 2x + 5` | ` 4x^3 + 2x + 5` |
| 賦值運算子 `assignB = B` | 同 `B` | `3x^2 + x` | `3x^2 + x` |
| 加法 `A + B` | `A`, `B` | `4x^3 + 3x^2 + 3x + 5` | `4x^3 + 3x^2 + 3x + 5` |
| 減法 `A - B` | `A`, `B` | `4x^3 - 3x^2 + x + 5` | `4x^3 - 3x^2 + x + 5` |
| 乘法 `A * B` | `A`, `B` | `12x^5 + 4x^4 + 6x^3 + 17x^2 + 5x` | `12x^5 + 4x^4 + 6x^3 + 17x^2 + 5x` |
| 求值 `A(2)` | `x = 2` | `41` | `41` |
| 求值 `B(2)` | `x = 2` | `14` | `14` |

---

### 測試輸入
---
```text
輸入多項式 A(項數 係數1 指數1 係數2 指數2 ...):
3 4 3 2 1 5 0
輸入多項式 B(項數 係數1 指數1 係數2 指數2 ...):
2 3 2 1 1
輸入 x 的值 : 2
```
---

### 測試輸出
---
```text
--- 運算結果 ---
A = 4x^3 + 2x + 5
B = 3x^2 + x
copyA = 4x^3 + 2x + 5
assignB = 3x^2 + x
A + B = 4x^3 + 3x^2 + 3x + 5
A - B = 4x^3 - 3x^2 + x + 5
A * B = 12x^5 + 4x^4 + 6x^3 + 17x^2 + 5x
A(2) = 41
B(2) = 14
```

---
## 效能分析
---

設兩個輸入多項式的非零項數分別為 `m` 與 `n`，`T` 為目前或結果多項式的項數。

| 函式 / 運算 | 時間複雜度 | 空間複雜度 | 說明 |
| --- | --- | --- | --- |
| **建構子 (`Polynomial`)** | $O(1)$ | $O(1)$ | 建立單一 `header` 節點並形成自指環狀串列 |
| **解構子 (`~Polynomial`)** | $O(T)$ | $O(1)$ | 逐一將節點串接回 `avail`，無需重新向作業系統申請 |
| **複製建構 / 賦值 (`=` / copy)** | $O(T)$ | $O(T)$ | 逐項複製節點建立獨立多項式 |
| **輸入 / 輸出 (`>>` / `<<`)** | $O(n)$ / $O(T)$ | $O(n)$ / $O(1)$ | 依序讀取或走訪環狀串列輸出外部表示法 |
| **加法 / 減法 (`+` / `-`)** | $O(m + n)$ | $O(m + n)$ | 雙指標同步走訪已排序指數，線性時間完成合併 |
| **乘法 (`*`)** | $O(m \cdot n \cdot T)$ | $O(m \cdot n)$ | 雙層迴圈逐項相乘並透過加法累加結果 |
| **求值 (`Evaluate`)** | $O(T)$ | $O(1)$ | 走訪串列中每一項計算 $c_i \cdot x^{e_i}$ 並累加 |


---
### 總結
---

* **最省配置開銷之處**：`avail` 串列可回收已銷毀多項式的節點，在反覆建立與運算時重複利用。
* **最耗時之處**：`operator*` 每次產生部分積後再做加法整合，當項數較多時乘法耗時會明顯上升。

---
## 效能量測
---
我使用 AI 生成的測量程式，使用 `<chrono>` 量測不同規模下 `operator+`、`operator*` 與 `Evaluate` 的執行時間（單位：微秒 $\mu\text{s}$）。

### 量測程式

```cpp
#include <iostream>
#include <sstream>
#include <chrono>
#include <cstdlib>
#include <ctime>

using namespace std;
using namespace std::chrono;

// 加上自己的程式

static Polynomial makeDescendingPoly(int sz, int seedOffset) {
    ostringstream oss;
    oss << sz;
    for (int i = 0; i < sz; ++i) {
        int exp = (sz - i) * 2;
        int coef = ((rand() + seedOffset) % 9) + 1;
        oss << " " << coef << " " << exp;
    }
    istringstream iss(oss.str());
    Polynomial p;
    iss >> p;
    return p;
}

int main() {
    srand(static_cast<unsigned int>(time(0)));
    int sizes[] = {10, 50, 100, 500};

    for (int sz : sizes) {
        Polynomial a = makeDescendingPoly(sz, 1);
        Polynomial b = makeDescendingPoly(sz, 3);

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


---
### 測試結果（參考數據）
---

```text
規模 10 項 -> 加法: 3 us, 乘法: 53 us, 求值: 9 us
規模 50 項 -> 加法: 24 us, 乘法: 2509 us, 求值: 4 us
規模 100 項 -> 加法: 52 us, 乘法: 12792 us, 求值: 10 us
規模 500 項 -> 加法: 560 us, 乘法: 1221239 us, 求值: 45 us
```

---
### 效能分析
---


* 加法（`operator+`）隨項數呈近似線性成長，符合 $O(m + n)$ 的預期表現。
* 乘法（`operator*`）因每次內層迴圈都建立暫存多項式並呼叫加法整合，規模放大時耗時成長最快。
* 求值（`Evaluate`）僅需單次走訪串列，耗時最低。

---
## 申論及開發報告
---

### 資料結構設計
---

### 1. **`Term` 結構**
* 儲存多項式單項的資訊：整數係數 `coef` 與整數指數 `exp`。
* 範例：就像一張商品價目表裡的其中一筆，例如 4x^3 → `coef = 4`、`exp = 3`。


### 2. **`Node` 節點**
* 用於構建附表頭節點（Header Node）的環狀鏈結串列。
* 每個節點包含一個 `Term`（`data`）與指向下一個節點的指標 `link`。
* 表頭節點固定設為 `exp = -1` 並形成自指環狀結構，讓空多項式與非空多項式有一致的走訪邊界，並搭配 Available List 重複利用節點。


### 3. **Available-Space List（`avail` 靜態指標與節點回收機制）**
* 管理已釋放但可重用的節點，減少頻繁 `new` / `delete` 的開銷。
* 就像社區共用的雨傘架或回收箱，有人不用就放回來，下一個人需要就直接拿，不用一直買新的。
  
 #### 核心運作：
* `getNode()`：優先從 `avail` 取出閒置節點並覆寫資料，若無可用節點才呼叫 `new` 配置。
* `retNode()`：將單一節點串回 `avail` 前端，供後續重複利用。
* `clearTerms()` 與解構子 `~Polynomial()`：清空項目或銷毀多項式時，將節點歸還至 `avail`。

### 4. **`Polynomial` 類別**
* 封裝多項式表示法與運算邏輯，核心成員為 `header` 指標與靜態 `avail` 串列。
  
 #### 功能：
* 輔助操作：`appendTerm()` 依序附加非零項、維持環狀結構。
* 生命週期與 I/O：支援輸入輸出運算子（`>>`、`<<`）、複製建構子、賦值運算子與解構子。
* 運算符重載與求值：支援 `+`、`-`、`*` 運算，以及計算多項式在指定 `x` 值結果的 `Evaluate(float x)`。


---
### 程式限制與未來改進
---


1. **乘法整合效率**：目前 `operator*` 每次產生部分積都呼叫 `total + partial`，若改為直接在單一結果串列上依指數插入合併，可減少重複走訪與暫存物件建立的成本。
2. **輸入格式驗證**：`operator>>` 假設輸入符合 $n$ 與嚴格遞減指數格式，若輸入亂序或負項數，可加入排序檢查或錯誤提示提升穩健性。
3. **指數型別與溢位**：當次方較大或係數連乘次數多時，`int` 係數與 `pow(x, exp)` 可能產生溢位或浮點數誤差，可依需求調整型別或改用快速冪。

---
## 心得討論
---


1. **環狀串列與表頭節點的實用性**
   * 加入 `header` 節點後，許多原本需要特判空串列或頭節點刪除的邊界情況都能統一處理，程式結構更乾淨，修改跟查看程式時會輕鬆一點。
3. **Available List 的記憶體回收概念**
   * 親手實作 `getNode` 與 `retNode` 後，更能體會動態資料結構中「回收再利用」與「避免記憶體洩漏」的重要性，就像生活中把能重複用的容器留下來，比一直丟掉再買新的更有效率。
5. **運算子多載與資源管理**
    * 實作 Copy Constructor、Assignment Operator 與 Destructor 讓我更了解 C++ 物件生命週期與深層複製的必要性。
6. **演算法複雜度與實測對照**
    * 透過加減法與乘法的複雜度分析及實際計時，清楚看到不同運算策略在資料量變大時的效能差異。
