#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;
using Clock = chrono::high_resolution_clock;

struct Node
{
    int row;
    int col;
    int value;
    Node* rowLink;
    Node* colLink;
};

class Matrix
{
private:
    int rows;
    int cols;
    Node* header;

    void initHeader()
    {
        header = new Node{ rows, cols, 0, nullptr, nullptr };
        header->rowLink = header;
        header->colLink = header;
    }

    void copyFrom(const Matrix& a)
    {
        rows = a.rows;
        cols = a.cols;
        initHeader();
        for (Node* cur = a.header->rowLink; cur != a.header; cur = cur->rowLink)
            insert(cur->row, cur->col, cur->value);
    }

public:
    Matrix(int r = 0, int c = 0) : rows(r < 0 ? 0 : r), cols(c < 0 ? 0 : c), header(nullptr)
    {
        initHeader();
    }

    void insert(int r, int c, int v)
    {
        if (r < 0 || r >= rows || c < 0 || c >= cols) return;

        Node* prev = header;
        Node* current = header->rowLink;
        while (current != header)
        {
            if (current->row > r) break;
            if (current->row == r && current->col >= c) break;
            prev = current;
            current = current->rowLink;
        }

        if (current != header && current->row == r && current->col == c)
        {
            if (v != 0) { current->value = v; return; }
            prev->rowLink = current->rowLink;
            Node* colPrev = header;
            while (colPrev->colLink != current) colPrev = colPrev->colLink;
            colPrev->colLink = current->colLink;
            delete current;
            return;
        }

        if (v == 0) return;

        Node* newNode = new Node{ r, c, v, current, nullptr };
        prev->rowLink = newNode;

        Node* colPrev = header;
        Node* colCurrent = header->colLink;
        while (colCurrent != header)
        {
            if (colCurrent->col > c) break;
            if (colCurrent->col == c && colCurrent->row >= r) break;
            colPrev = colCurrent;
            colCurrent = colCurrent->colLink;
        }
        newNode->colLink = colCurrent;
        colPrev->colLink = newNode;
    }

    void clear()
    {
        if (!header) return;
        Node* cur = header->rowLink;
        while (cur != header)
        {
            Node* next = cur->rowLink;
            delete cur;
            cur = next;
        }
        header->rowLink = header;
        header->colLink = header;
    }

    ~Matrix()
    {
        clear();
        delete header;
        header = nullptr;
    }

    Matrix(const Matrix& a) : rows(0), cols(0), header(nullptr) { copyFrom(a); }

    Matrix& operator=(const Matrix& a)
    {
        if (this == &a) return *this;
        clear();
        delete header;
        header = nullptr;
        copyFrom(a);
        return *this;
    }

    Matrix operator+(const Matrix& b) const
    {
        Matrix result(rows, cols);
        if (rows != b.rows || cols != b.cols) return result;
        Node* p = header->rowLink;
        Node* q = b.header->rowLink;
        while (p != header && q != b.header)
        {
            if (p->row == q->row && p->col == q->col)
            {
                int sum = p->value + q->value;
                if (sum != 0) result.insert(p->row, p->col, sum);
                p = p->rowLink;
                q = q->rowLink;
            }
            else if (p->row < q->row || (p->row == q->row && p->col < q->col))
            {
                result.insert(p->row, p->col, p->value);
                p = p->rowLink;
            }
            else
            {
                result.insert(q->row, q->col, q->value);
                q = q->rowLink;
            }
        }
        while (p != header) { result.insert(p->row, p->col, p->value); p = p->rowLink; }
        while (q != b.header) { result.insert(q->row, q->col, q->value); q = q->rowLink; }
        return result;
    }

    Matrix operator-(const Matrix& b) const
    {
        Matrix result(rows, cols);
        if (rows != b.rows || cols != b.cols) return result;
        Node* p = header->rowLink;
        Node* q = b.header->rowLink;
        while (p != header && q != b.header)
        {
            if (p->row == q->row && p->col == q->col)
            {
                int diff = p->value - q->value;
                if (diff != 0) result.insert(p->row, p->col, diff);
                p = p->rowLink;
                q = q->rowLink;
            }
            else if (p->row < q->row || (p->row == q->row && p->col < q->col))
            {
                result.insert(p->row, p->col, p->value);
                p = p->rowLink;
            }
            else
            {
                result.insert(q->row, q->col, -q->value);
                q = q->rowLink;
            }
        }
        while (p != header) { result.insert(p->row, p->col, p->value); p = p->rowLink; }
        while (q != b.header) { result.insert(q->row, q->col, -q->value); q = q->rowLink; }
        return result;
    }

    Matrix Transpose() const
    {
        Matrix result(cols, rows);
        for (int c = 0; c < cols; ++c)
        {
            Node* cur = header->rowLink;
            while (cur != header)
            {
                if (cur->col == c) result.insert(cur->col, cur->row, cur->value);
                cur = cur->rowLink;
            }
        }
        return result;
    }

    Matrix operator*(const Matrix& b) const
    {
        Matrix result(rows, b.cols);
        if (cols != b.rows) return result;
        Matrix bt = b.Transpose();
        for (int i = 0; i < rows; ++i)
        {
            Node* rowStartA = header->rowLink;
            while (rowStartA != header && rowStartA->row < i) rowStartA = rowStartA->rowLink;
            if (rowStartA == header || rowStartA->row > i) continue;

            for (int j = 0; j < b.cols; ++j)
            {
                Node* rowStartB = bt.header->rowLink;
                while (rowStartB != bt.header && rowStartB->row < j) rowStartB = rowStartB->rowLink;
                if (rowStartB == bt.header || rowStartB->row > j) continue;

                Node* p = rowStartA;
                Node* q = rowStartB;
                int sum = 0;
                while (p != header && p->row == i && q != bt.header && q->row == j)
                {
                    if (p->col == q->col) { sum += p->value * q->value; p = p->rowLink; q = q->rowLink; }
                    else if (p->col < q->col) p = p->rowLink;
                    else q = q->rowLink;
                }
                if (sum != 0) result.insert(i, j, sum);
            }
        }
        return result;
    }
};

struct Term { int r, c, v; };

vector<Term> generateTerms(int rows, int cols, int nnz, unsigned int seed)
{
    mt19937 rng(seed);
    uniform_int_distribution<int> rowDist(0, rows - 1);
    uniform_int_distribution<int> colDist(0, cols - 1);
    uniform_int_distribution<int> valDist(1, 9);

    vector<Term> terms;
    terms.reserve(nnz);
    for (int i = 0; i < nnz; ++i)
        terms.push_back({ rowDist(rng), colDist(rng), valDist(rng) });
    return terms;
}

template <typename Func>
double measureMs(Func fn, int repeat)
{
    double totalMs = 0.0;
    for (int i = 0; i < repeat; ++i)
    {
        auto start = Clock::now();
        fn();
        auto end = Clock::now();
        totalMs += chrono::duration<double, milli>(end - start).count();
    }
    return totalMs / repeat;
}

int main()
{
    struct Case { int n; int nnz; int repeat; };
    vector<Case> cases = {
        {100,  200,  5},
        {200,  500,  3},
        {300,  1000, 2},
        {500,  1500, 1}
    };

    cout << left
        << setw(12) << "Size(NxN)"
        << setw(10) << "NNZ"
        << setw(14) << "Insert(ms)"
        << setw(14) << "Add(ms)"
        << setw(14) << "Sub(ms)"
        << setw(14) << "Trans(ms)"
        << setw(14) << "Mul(ms)" << "\n";
    cout << string(92, '-') << "\n";
    cout << fixed << setprecision(3);

    volatile int sink = 0;
    for (const auto& tc : cases)
    {
        auto termsA = generateTerms(tc.n, tc.n, tc.nnz, 42);
        auto termsB = generateTerms(tc.n, tc.n, tc.nnz, 1337);

        Matrix A(tc.n, tc.n), B(tc.n, tc.n);

        double tInsert = measureMs([&]() {
            Matrix tmp(tc.n, tc.n);
            for (const auto& t : termsA) tmp.insert(t.r, t.c, t.v);
            }, tc.repeat);

        for (const auto& t : termsA) A.insert(t.r, t.c, t.v);
        for (const auto& t : termsB) B.insert(t.r, t.c, t.v);

        double tAdd = measureMs([&]() { Matrix C = A + B; sink += (C.operator+(Matrix(0, 0)), 1); }, tc.repeat);
        double tSub = measureMs([&]() { Matrix C = A - B; sink += 1; }, tc.repeat);
        double tTrans = measureMs([&]() { Matrix C = A.Transpose(); sink += 1; }, tc.repeat);
        double tMul = measureMs([&]() { Matrix C = A * B; sink += 1; }, tc.repeat);

        cout << left
            << setw(12) << (to_string(tc.n) + "x" + to_string(tc.n))
            << setw(10) << tc.nnz
            << setw(14) << tInsert
            << setw(14) << tAdd
            << setw(14) << tSub
            << setw(14) << tTrans
            << setw(14) << tMul << "\n";
    }
    (void)sink;

    return 0;
}
