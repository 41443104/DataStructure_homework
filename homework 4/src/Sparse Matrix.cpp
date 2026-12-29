#include <algorithm>
#include <iostream>
using namespace std;

struct Node {
    int row, col, value;
    Node* rowLink;
    Node* colLink;
};

class Matrix {
    int rows, cols;
    Node* header;

public:
    Matrix(int r = 0, int c = 0) : rows(r < 0 ? 0 : r), cols(c < 0 ? 0 : c) {
        header = new Node{};
        header->rowLink = header;
        header->colLink = header;
    }

    // 依照 row、col 與 col、row 的順序插入同一個節點。
    void insert(int r, int c, int v) {
        if (r < 0 || r >= rows || c < 0 || c >= cols) return;

        Node* rp = header;
        while (rp->rowLink != header &&
              (rp->rowLink->row < r ||
              (rp->rowLink->row == r && rp->rowLink->col < c)))
            rp = rp->rowLink;

        Node* old = rp->rowLink;
        if (old != header && old->row == r && old->col == c) {
            if (v != 0) {
                old->value = v;
                return;
            }

            Node* cp = header;
            while (cp->colLink != old)
                cp = cp->colLink;

            rp->rowLink = old->rowLink;
            cp->colLink = old->colLink;

            delete old;
            return;
        }

        if (v == 0) return;

        Node* cp = header;
        while (cp->colLink != header &&
              (cp->colLink->col < c ||
              (cp->colLink->col == c && cp->colLink->row < r)))
            cp = cp->colLink;

        Node* node = new Node{r, c, v, rp->rowLink, cp->colLink};

        rp->rowLink = node;
        cp->colLink = node;
    }

    // 節點由兩條串列共用，因此只沿 rowLink 刪除一次。
    void clear() {
        Node* p = header->rowLink;

        while (p != header) {
            Node* next = p->rowLink;
            delete p;
            p = next;
        }

        header->rowLink = header;
        header->colLink = header;
    }

    ~Matrix() {
        clear();
        delete header;
    }

    // 深層複製
    Matrix(const Matrix& a) : Matrix(a.rows, a.cols) {
        for (Node* p = a.header->rowLink; p != a.header; p = p->rowLink)
            insert(p->row, p->col, p->value);
    }

    Matrix& operator=(const Matrix& a) {
        if (this == &a) return *this;

        Matrix temp(a);

        swap(rows, temp.rows);
        swap(cols, temp.cols);
        swap(header, temp.header);

        return *this;
    }

    int getRows() const {
        return rows;
    }

    int getCols() const {
        return cols;
    }

    // 兩條排序串列合併
    Matrix operator+(const Matrix& b) const {
        if (rows != b.rows || cols != b.cols)
            return Matrix();

        Matrix result(rows, cols);

        Node* p = header->rowLink;
        Node* q = b.header->rowLink;

        while (p != header && q != b.header) {
            if (p->row == q->row && p->col == q->col) {
                result.insert(p->row, p->col, p->value + q->value);
                p = p->rowLink;
                q = q->rowLink;
            }
            else if (p->row < q->row ||
                    (p->row == q->row && p->col < q->col)) {
                result.insert(p->row, p->col, p->value);
                p = p->rowLink;
            }
            else {
                result.insert(q->row, q->col, q->value);
                q = q->rowLink;
            }
        }

        while (p != header) {
            result.insert(p->row, p->col, p->value);
            p = p->rowLink;
        }

        while (q != b.header) {
            result.insert(q->row, q->col, q->value);
            q = q->rowLink;
        }

        return result;
    }

    Matrix operator-(const Matrix& b) const {
        if (rows != b.rows || cols != b.cols)
            return Matrix();

        Matrix result(rows, cols);

        Node* p = header->rowLink;
        Node* q = b.header->rowLink;

        while (p != header && q != b.header) {
            if (p->row == q->row && p->col == q->col) {
                result.insert(p->row, p->col, p->value - q->value);
                p = p->rowLink;
                q = q->rowLink;
            }
            else if (p->row < q->row ||
                    (p->row == q->row && p->col < q->col)) {
                result.insert(p->row, p->col, p->value);
                p = p->rowLink;
            }
            else {
                result.insert(q->row, q->col, -q->value);
                q = q->rowLink;
            }
        }

        while (p != header) {
            result.insert(p->row, p->col, p->value);
            p = p->rowLink;
        }

        while (q != b.header) {
            result.insert(q->row, q->col, -q->value);
            q = q->rowLink;
        }

        return result;
    }

    // A 的第 i 列與 B 的第 j 行做內積。
    Matrix operator*(const Matrix& b) const {
        if (cols != b.rows)
            return Matrix();

        Matrix result(rows, b.cols);

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < b.cols; ++j) {
                int sum = 0;

                Node* p = header->rowLink;
                Node* q = b.header->colLink;

                while (p != header && p->row < i)
                    p = p->rowLink;

                while (q != b.header && q->col < j)
                    q = q->colLink;

                while (p != header && q != b.header &&
                       p->row == i && q->col == j) {

                    if (p->col == q->row) {
                        sum += p->value * q->value;
                        p = p->rowLink;
                        q = q->colLink;
                    }
                    else if (p->col < q->row) {
                        p = p->rowLink;
                    }
                    else {
                        q = q->colLink;
                    }
                }

                result.insert(i, j, sum);
            }
        }

        return result;
    }

    Matrix Transpose() const {
        Matrix result(cols, rows);

        for (Node* p = header->rowLink; p != header; p = p->rowLink)
            result.insert(p->col, p->row, p->value);

        return result;
    }

    friend istream& operator>>(istream& is, Matrix& m);
    friend ostream& operator<<(ostream& os, const Matrix& m);
};

// 第一行輸入維度，接著輸入三元組，以 -1 -1 0 結束。
istream& operator>>(istream& is, Matrix& m) {
    int r, c;

    if (!(is >> r >> c))
        return is;

    if (r < 0 || c < 0) {
        is.setstate(ios::failbit);
        return is;
    }

    Matrix temp(r, c);

    int row, col, value;
    int lastRow = -1, lastCol = -1;
    bool finished = false;

    while (is >> row >> col >> value) {
        if (row == -1 && col == -1 && value == 0) {
            finished = true;
            break;
        }

        if (row < 0 || row >= r ||
            col < 0 || col >= c ||
            row < lastRow ||
            (row == lastRow && col <= lastCol)) {

            is.setstate(ios::failbit);
            return is;
        }

        temp.insert(row, col, value);

        lastRow = row;
        lastCol = col;
    }

    if (!finished) {
        is.setstate(ios::failbit);
        return is;
    }

    m = temp;
    return is;
}

ostream& operator<<(ostream& os, const Matrix& m) {
    os << m.rows << ' ' << m.cols << '\n';

    for (Node* p = m.header->rowLink; p != m.header; p = p->rowLink) {
        os << '(' << p->row << ", "
           << p->col << ", "
           << p->value << ")\n";
    }

    return os;
}

int main() {
    Matrix A, B;
    int choice = -1;

    cout << "請輸入矩陣 A：\n";
    if (!(cin >> A)) {
        cout << "矩陣 A 輸入錯誤！\n";
        return 1;
    }

    cout << "請輸入矩陣 B：\n";
    if (!(cin >> B)) {
        cout << "矩陣 B 輸入錯誤！\n";
        return 1;
    }

    while (choice != 0) {
        cout << "\n=== Sparse Matrix 功能選單 ===\n";
        cout << "1. A + B\n";
        cout << "2. A - B\n";
        cout << "3. A * B\n";
        cout << "4. 轉置\n";
        cout << "5. 顯示\n";
        cout << "0. 離開\n";
        cout << "選擇: ";

        if (!(cin >> choice)) {
            cout << "輸入錯誤！\n";
            return 1;
        }

        switch (choice) {
        case 1:
            if (A.getRows() == B.getRows() &&
                A.getCols() == B.getCols()) {

                cout << "\nA + B:\n" << A + B;
            }
            else {
                cout << "矩陣大小不同，無法相加！\n";
            }
            break;

        case 2:
            if (A.getRows() == B.getRows() &&
                A.getCols() == B.getCols()) {

                cout << "\nA - B:\n" << A - B;
            }
            else {
                cout << "矩陣大小不同，無法相減！\n";
            }
            break;

        case 3:
            if (A.getCols() == B.getRows()) {
                cout << "\nA * B:\n" << A * B;
            }
            else {
                cout << "矩陣大小不符合乘法條件！\n";
            }
            break;

        case 4:
            cout << "\nTranspose of A:\n" << A.Transpose();
            cout << "\nTranspose of B:\n" << B.Transpose();
            break;

        case 5:
            cout << "\nMatrix A:\n" << A;
            cout << "\nMatrix B:\n" << B;
            break;

        case 0:
            cout << "離開...\n";
            break;

        default:
            cout << "選擇無效！\n";
        }
    }

    return 0;
}