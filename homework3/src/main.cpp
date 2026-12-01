#include <iostream>
#include <cmath>
using namespace std;

/* ============================================================
   1. ChainNode<T>：一個節點（資料 + 指向下一個節點的指標）
   ============================================================ */
template <class T> class Chain;
template <class T> class ChainIterator;

template <class T>
class ChainNode
{
    friend class Chain<T>;
    friend class ChainIterator<T>;
public:
    ChainNode(){this->link=nullptr;}//建構子
    ChainNode(const T&data){this->data=data;this->link=nullptr;}
    ChainNode(const T&data,ChainNode<T>*link){this->data=data;this->link=link;}
private:
    T data;
    ChainNode<T>* link;
};

/* ============================================================
   2. Chain<T>：整條（直線）鏈結串列，記住 first 和 last
   ============================================================ */
template <class T>
class Chain
{
public:
    typedef ChainIterator<T> iterator;

    Chain(){first=nullptr;last=nullptr;}
    ~Chain()
    {
        while (first != nullptr)
        {
            ChainNode<T>* next = first->link; // 先記住下一個
            delete first;                     // 再刪
            first = next;                     // 再往前
        }
    }
    // 禁止複製，避免兩條串列指到同一批節點而重複 delete
    Chain(const Chain&) = delete;
    Chain& operator=(const Chain&) = delete;

    void InsertBack(const T& e);
    iterator Begin();
    iterator End();
private:
    ChainNode<T>* first;
    ChainNode<T>* last;
};

template <class T>
void Chain<T>::InsertBack(const T& e)
{
    ChainNode<T>* newNode = new ChainNode<T>(e);
    if (first == nullptr)
    {
        first = newNode;
        last = newNode;
    }
    else
    {
        last->link = newNode;
        last = newNode;
    }
}

/* ============================================================
   3. ChainIterator<T>：記住「目前走到哪個節點」
   ============================================================ */
template <class T>
class ChainIterator
{
public:
    ChainIterator(ChainNode<T>* startNode = nullptr) { current = startNode; }
    T& operator*() const { return current->data; }
    ChainIterator& operator++() { current = current->link; return *this; }
    bool operator!=(const ChainIterator& right) const { return current != right.current; }
    bool operator==(const ChainIterator& right) const { return current == right.current; }
private:
    ChainNode<T>* current;
};

// Begin / End 要寫在 ChainIterator 完整定義之後
template <class T>
typename Chain<T>::iterator Chain<T>::Begin() { return iterator(first); }

template <class T>
typename Chain<T>::iterator Chain<T>::End() { return iterator(nullptr); }

/* ============================================================
   4. Polynomial：環狀串列 + header node + available-space list
   每個節點：coef（係數）、exp（指數）、link
   ============================================================ */
struct PolyNode
{
    int coef;
    int exp;
    PolyNode* link;
};

class Polynomial
{
    friend istream& operator>>(istream& is, Polynomial& x);
    friend ostream& operator<<(ostream& os, const Polynomial& x);
public:
    Polynomial();                                  // 空多項式（只有 header node）
    Polynomial(const Polynomial& a);               // (c) 複製建構子
    ~Polynomial();                                 // (e) 解構子
    const Polynomial& operator=(const Polynomial& a); // (d) 賦值
    Polynomial operator+(const Polynomial& b) const;  // (f)
    Polynomial operator-(const Polynomial& b) const;  // (g)
    Polynomial operator*(const Polynomial& b) const;  // (h)
    float Evaluate(float x) const;                    // (i)

    static int AvailableCount();   // 目前 available-space list 有幾個節點（測試用）
    static void FreeAvailable();   // 程式結束前真正 delete 掉 available-space list
private:
    PolyNode* head;                // header node（exp = -1），串列是環狀的
    static PolyNode* av;           // available-space list

    static PolyNode* GetNode();            // 先從 av 拿，沒有才 new
    static void RetNode(PolyNode* x);      // 還給 av
    static PolyNode* Attach(int c, int e, PolyNode* last); // 接在 last 後面，回傳新的 last
    void Clear();                          // 把所有項還給 av，只留 header
    void AddTerm(int c, int e);            // 依指數由大到小插入一項（相同指數就合併）
    Polynomial Combine(const Polynomial& b, int sign) const; // this + sign * b
};

PolyNode* Polynomial::av = nullptr;

/* ---------- available-space list ---------- */
PolyNode* Polynomial::GetNode()
{
    PolyNode* x;
    if (av != nullptr)
    {
        x = av;
        av = av->link;
    }
    else
    {
        x = new PolyNode;
    }
    x->coef = 0;
    x->exp = 0;
    x->link = nullptr;
    return x;
}

void Polynomial::RetNode(PolyNode* x)
{
    x->link = av;
    av = x;
}

int Polynomial::AvailableCount()
{
    int n = 0;
    for (PolyNode* p = av; p != nullptr; p = p->link) n++;
    return n;
}

void Polynomial::FreeAvailable()
{
    while (av != nullptr)
    {
        PolyNode* next = av->link;
        delete av;
        av = next;
    }
}

/* ---------- 基本工具 ---------- */
PolyNode* Polynomial::Attach(int c, int e, PolyNode* last)
{
    PolyNode* x = GetNode();
    x->coef = c;
    x->exp = e;
    x->link = last->link;   // last->link 本來就是 header，所以新節點也指回 header（環狀）
    last->link = x;
    return x;
}

void Polynomial::Clear()
{
    PolyNode* p = head->link;
    while (p != head)
    {
        PolyNode* next = p->link;
        RetNode(p);
        p = next;
    }
    head->link = head;
}

void Polynomial::AddTerm(int c, int e)
{
    if (c == 0) return;
    PolyNode* prev = head;
    PolyNode* cur = head->link;
    while (cur != head && cur->exp > e)
    {
        prev = cur;
        cur = cur->link;
    }
    if (cur != head && cur->exp == e)
    {
        cur->coef += c;
        if (cur->coef == 0)          // 係數加到 0，這一項移除
        {
            prev->link = cur->link;
            RetNode(cur);
        }
    }
    else
    {
        PolyNode* x = GetNode();
        x->coef = c;
        x->exp = e;
        x->link = cur;
        prev->link = x;
    }
}

/* ---------- (c)(d)(e) 三法則 ---------- */
Polynomial::Polynomial()
{
    head = GetNode();
    head->exp = -1;
    head->link = head;               // 空的環狀串列：header 指向自己
}

Polynomial::Polynomial(const Polynomial& a)
{
    head = GetNode();
    head->exp = -1;
    head->link = head;
    PolyNode* last = head;
    for (PolyNode* p = a.head->link; p != a.head; p = p->link)
        last = Attach(p->coef, p->exp, last);
}

Polynomial::~Polynomial()
{
    Clear();
    RetNode(head);                   // header 也還給 available-space list
    head = nullptr;
}

const Polynomial& Polynomial::operator=(const Polynomial& a)
{
    if (this != &a)                  // 防止自己指定給自己
    {
        Clear();
        PolyNode* last = head;
        for (PolyNode* p = a.head->link; p != a.head; p = p->link)
            last = Attach(p->coef, p->exp, last);
    }
    return *this;
}

/* ---------- (a)(b) 輸入與輸出 ---------- */
istream& operator>>(istream& is, Polynomial& x)
{
    int n;
    if (!(is >> n)) return is;
    x.Clear();
    for (int i = 0; i < n; i++)
    {
        int c, e;
        if (!(is >> c >> e)) break;
        x.AddTerm(c, e);             // 就算輸入沒排好也能自動排序、合併
    }
    return is;
}

ostream& operator<<(ostream& os, const Polynomial& x)
{
    if (x.head->link == x.head)
    {
        os << "0";
        return os;
    }
    bool firstTerm = true;
    for (PolyNode* p = x.head->link; p != x.head; p = p->link)
    {
        int c = p->coef;
        int e = p->exp;
        if (firstTerm)
        {
            if (c < 0) os << "-";
            firstTerm = false;
        }
        else
        {
            os << (c < 0 ? " - " : " + ");
        }
        int a = (c < 0) ? -c : c;
        if (e == 0)
        {
            os << a;
        }
        else
        {
            if (a != 1) os << a;
            os << "x";
            if (e != 1) os << "^" << e;
        }
    }
    return os;
}

/* ---------- (f)(g) 加法、減法：兩個指標一起走，像合併排序串列 ---------- */
Polynomial Polynomial::Combine(const Polynomial& b, int sign) const
{
    Polynomial c;
    PolyNode* lastC = c.head;
    PolyNode* pa = head->link;
    PolyNode* pb = b.head->link;
    while (pa != head && pb != b.head)
    {
        if (pa->exp == pb->exp)
        {
            int s = pa->coef + sign * pb->coef;
            if (s != 0) lastC = Attach(s, pa->exp, lastC);
            pa = pa->link;
            pb = pb->link;
        }
        else if (pa->exp > pb->exp)
        {
            lastC = Attach(pa->coef, pa->exp, lastC);
            pa = pa->link;
        }
        else
        {
            lastC = Attach(sign * pb->coef, pb->exp, lastC);
            pb = pb->link;
        }
    }
    for (; pa != head; pa = pa->link)
        lastC = Attach(pa->coef, pa->exp, lastC);
    for (; pb != b.head; pb = pb->link)
        lastC = Attach(sign * pb->coef, pb->exp, lastC);
    return c;
}

Polynomial Polynomial::operator+(const Polynomial& b) const { return Combine(b, 1); }
Polynomial Polynomial::operator-(const Polynomial& b) const { return Combine(b, -1); }

/* ---------- (h) 乘法：A 的每一項乘 B 的所有項得到一列 temp，再用加法累積 ---------- */
Polynomial Polynomial::operator*(const Polynomial& b) const
{
    Polynomial result;
    for (PolyNode* pa = head->link; pa != head; pa = pa->link)
    {
        Polynomial temp;
        PolyNode* lastT = temp.head;
        for (PolyNode* pb = b.head->link; pb != b.head; pb = pb->link)
            lastT = Attach(pa->coef * pb->coef, pa->exp + pb->exp, lastT); // 指數仍由大到小
        result = result + temp;
    }
    return result;
}

/* ---------- (i) 代入 x ---------- */
float Polynomial::Evaluate(float x) const
{
    float result = 0;
    for (PolyNode* p = head->link; p != head; p = p->link)
        result += p->coef * (float)pow(x, p->exp);
    return result;
}

/* ============================================================
   測試用 main
   ============================================================ */
static void ChainDemo()
{
    Chain<int> c;
    c.InsertBack(3);
    c.InsertBack(5);
    c.InsertBack(8);

    Chain<int>::iterator xHere = c.Begin();
    Chain<int>::iterator xEnd = c.End();
    cout << "Chain 內容: ";
    for (; xHere != xEnd; ++xHere)
        cout << *xHere << ' ';
    cout << '\n';
}

int main()
{
    {
        Polynomial A, B;
        int choice;
        float x;
        do
        {
            cout << "\n===== 選單 =====\n";
            cout << "1. 輸入 A\n";
            cout << "2. 輸入 B\n";
            cout << "3. 顯示 A 和 B\n";
            cout << "4. A + B\n";
            cout << "5. A - B\n";
            cout << "6. A * B\n";
            cout << "7. 代入 x 求 A 的值\n";
            cout << "8. 代入 x 求 B 的值\n";
            cout << "9. 測試複製建構子與賦值\n";
            cout << "10. 測試 Chain 與 ChainIterator\n";
            cout << "11. 顯示 available-space list 的節點數\n";
            cout << "0. 離開\n";
            cout << "請選擇: ";
            if (!(cin >> choice)) break;
            switch (choice)
            {
            case 1:
                cout << "輸入格式: n c1 e1 c2 e2 ... cn en\n";
                cin >> A;
                break;
            case 2:
                cout << "輸入格式: n c1 e1 c2 e2 ... cn en\n";
                cin >> B;
                break;
            case 3:
                cout << "A = " << A << '\n';
                cout << "B = " << B << '\n';
                break;
            case 4:
                cout << "A + B = " << (A + B) << '\n';
                break;
            case 5:
                cout << "A - B = " << (A - B) << '\n';
                break;
            case 6:
                cout << "A * B = " << (A * B) << '\n';
                break;
            case 7:
                cout << "x = ";
                cin >> x;
                cout << "A(" << x << ") = " << A.Evaluate(x) << '\n';
                break;
            case 8:
                cout << "x = ";
                cin >> x;
                cout << "B(" << x << ") = " << B.Evaluate(x) << '\n';
                break;
            case 9:
            {
                Polynomial C(A);          // 複製建構子
                cout << "C(A) = " << C << '\n';
                C = B;                    // 賦值
                cout << "C = B -> " << C << '\n';
                C = C;                    // 自己指定給自己
                cout << "C = C -> " << C << '\n';
                break;
            }
            case 10:
                ChainDemo();
                break;
            case 11:
                cout << "available-space list 目前有 " << Polynomial::AvailableCount() << " 個節點\n";
                break;
            case 0:
                cout << "結束程式\n";
                break;
            default:
                cout << "無效選項\n";
            }
        } while (choice != 0);
    }                                   // A、B 在這裡解構，節點回到 available-space list
    Polynomial::FreeAvailable();        // 最後真正釋放，避免記憶體洩漏
    return 0;
}
