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

int main() {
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
