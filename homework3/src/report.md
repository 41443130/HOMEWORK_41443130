# 41443130

作業三

## 解題說明
問題描述<br>
這次要自己做一條鏈結串列,再用它的概念做多項式。依序實作ChainNode、Chain、ChainIterator,最後是Polynomial。
Polynomial要用「有header node的環狀鏈結串列」存,每個節點有三個資料:係數coef、指數exp、link。
刪掉的節點不直接delete,要還給available-space list(可用空間串列)。
題目要寫的函式有(a)>>(b)<<(c)複製建構子(d)指定運算子(e)解構子(f)加法(g)減法(h)乘法(i)Evaluate<br>

想法<br>
1.ChainNode:一個節點,存data和link(指向下一個節點)<br>
2.Chain:整條直線串列,只記住first(第一個節點)和last(最後一個節點)。有last的話InsertBack不用從頭走到尾,直接接在last後面,這個跟之前學的linked queue的push一樣<br>
3.ChainIterator:用來走訪串列,裡面只有一個current指向目前的節點。要寫`*`(讀資料)、`++`(移到下一個)、`==`和`!=`(比較位置)。Begin()回傳指向first的迭代器,End()回傳current是nullptr的迭代器(最後一個節點的下一個位置),所以for迴圈`it != End()`剛好走完就停<br>
4.Polynomial用環狀串列加header node。header node的exp設-1,空的多項式就是header自己指向自己,這樣空的、不空的處理方式一樣,不用特別判斷nullptr<br>
5.available-space list:用一個static的av指標。GetNode()先看av有沒有現成的節點,有就拿來用,沒有才new。RetNode()把節點接回av的最前面。這樣節點可以重複使用,不用一直new和delete<br>
6.operator>>:每讀一項就用AddTerm依指數由大到小插進去,相同指數就把係數加起來,加完變0就移除這一項。所以使用者亂序輸入或寫重複指數也沒問題<br>
7.operator+和operator-:兩個多項式都排好了,用兩個指標一起走,比較目前的指數,大的先放進結果,指數一樣就係數相加(減法是b的係數變負號),加完是0就不放。減法和加法只差一個sign,所以共用一個Combine函式<br>
8.operator*:A的每一項乘B的所有項放進temp(指數仍由大到小),再把temp加進result<br>
9.Evaluate:每一項算coef*pow(x,exp)後加總<br>
10.複製建構子、指定運算子、解構子:因為節點是動態配置的,預設的複製只會複製指標,兩個物件會指到同一批節點,結束時會重複釋放,所以要自己寫。三個要一起寫<br>

## 舉例說明
(x+1)(x+1):
|a的項 |乘b所有項得到的temp|result(用+累積)|
|---|---|---|
|x    | x^2,x              |x^2+x             |
|1    | x,1                |x^2+2x+1          |

環狀串列(header node)的樣子,例如 3x^2 + 2x + 1:
```
head(exp=-1) -> [3|2] -> [2|1] -> [1|0] -> 回到head
```
空的多項式:
```
head(exp=-1) -> 回到head自己
```

## 輸入格式
項數 係數 指數 係數 指數...,例如 `3 2 3 2 1 -5 0` 代表 2x^3 + 2x - 5<br>
這次係數都是整數(題目寫integers),只有Evaluate的x和回傳值是float<br>
## 選單功能<br>
1.輸入A<br>
2.輸入B<br>
3.顯示A和B<br>
4.A+B<br>
5.A-B<br>
6.A*B<br>
7.代入x求A的值<br>
8.代入x求B的值<br>
9.測試複製建構子與指定運算子<br>
10.測試Chain與ChainIterator<br>
11.顯示available-space list的節點數<br>
0.離開<br>

## 程式實作
```cpp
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
    ChainNode() : data(), link(nullptr) {}
    ChainNode(const T& d) : data(d), link(nullptr) {}
    ChainNode(const T& d, ChainNode<T>* l) : data(d), link(l) {}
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

    Chain() : first(nullptr), last(nullptr) {}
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
```

## 效能分析
設A有N項,B有M項<br>
|函式|時間複雜度|額外空間|
|---|---|---|
|Chain::InsertBack|O(1)(因為有last)|O(1)|
|Chain解構子|O(n)|O(1)|
|ChainIterator的`*`、`++`、`==`、`!=`|O(1)|O(1)|
|GetNode、RetNode|O(1)|O(1)|
|複製建構子、operator=|O(N)|O(N)|
|解構子|O(N)|O(1)|
|operator>>|最佳O(n),最差$O(n^2)$|O(n)|
|operator<<|O(N)|O(1)|
|Evaluate|O(N)|O(1)|
|operator+、operator-|O(N+M)|O(N+M)|
|operator*|最差$O(N^2 M)$|O(NM)|

## 說明
Chain::InsertBack:有存last,新節點直接接在last後面再移動last,不用走過整條串列。如果只有first,每次要走到最後,是O(n)<br>
operator>>:每一項都用AddTerm從header開始往後找位置。如果輸入是由大到小,每一項都要走到最後面,第i項走i步,總共O(n^2);如果是由小到大輸入,每一項都插在最前面,是O(n)<br>
operator+、operator-:兩個多項式都排好了,兩個指標各走一遍,每一項只處理一次,結果最多N+M項<br>
operator*:外層N圈,每圈做一個temp(O(M)),再做一次加法,這時result最多有i·M項,總成本約M+2M+...+NM,也就是O(N^2 M)<br>
解構子:雖然節點沒有真的delete,還是要一個一個還給av,所以是O(N)。如果有保存最後一個節點的指標,環狀串列可以一次把整串接到av上,變成O(1)<br>
Available-space list:GetNode和RetNode都只改幾個指標,O(1)。節點會被重複使用,可以減少new和delete的次數<br>

## 測試與驗證
### 編譯與執行
```shell
$ cl /EHsc /utf-8 homework3.cpp
$ chcp 65001
$ homework3.exe
```
### 測試案例
|測試目的|A輸入|B輸入|預期結果|
|---|---|---|---|
|基本|2 1 1 1 0|2 1 1 1 0|A+B=2x + 2、A-B=0、A*B=x^2 + 2x + 1|
|係數相消|2 1 1 1 0|2 -1 1 -1 0|A+B=0、A-B=2x + 2、A*B=-x^2 - 2x - 1|
|亂序加重複的指數|4 1 0 3 2 2 1 5 2||A=8x^2 + 2x + 1|
|零多項式|0|2 1 1 1 0|A=0、A+B=x + 1、A-B=-x - 1、A*B=0|
|項數不同|3 3 5 2 2 -7 0|2 4 5 1 1|A+B=7x^5 + 2x^2 + x - 7、A-B=-x^5 + 2x^2 - x - 7、A*B=12x^10 + 8x^7 + 3x^6 - 28x^5 + 2x^3 - 7x|
|代入求值|3 3 2 2 1 1 0||x=2時,A(2)=17|
|複製與指定|3 3 2 2 1 1 0|1 4 5|C(A)=3x^2 + 2x + 1、C=B變成4x^5、C=C還是4x^5|
|Chain與迭代器|(程式內建 3 5 8)||印出 3 5 8|

### 輸入與輸出(項數不同的例子)
```shell
請選擇: 1
輸入格式: n c1 e1 c2 e2 ... cn en
3 3 5 2 2 -7 0
請選擇: 2
輸入格式: n c1 e1 c2 e2 ... cn en
2 4 5 1 1
請選擇: 3
A = 3x^5 + 2x^2 - 7
B = 4x^5 + x
請選擇: 4
A + B = 7x^5 + 2x^2 + x - 7
請選擇: 5
A - B = -x^5 + 2x^2 - x - 7
請選擇: 6
A * B = 12x^10 + 8x^7 + 3x^6 - 28x^5 + 2x^3 - 7x
請選擇: 7
x = 2
A(2) = 97
請選擇: 10
Chain 內容: 3 5 8
請選擇: 0
結束程式
```
手算驗證:A(2)=3·32+2·4-7=97,A*B的x^10項是3·4=12,x^7項是2·4=8,其他也都對得起來<br>

### Available-space list 測試
輸入A=x+1、B=x+1之後,連續做兩次A+B,每次看選單11:
```shell
available-space list 目前有 0 個節點
A + B = 2x + 2
available-space list 目前有 3 個節點
A + B = 2x + 2
available-space list 目前有 3 個節點
```
第一次A+B做出來的暫時多項式(header加2項)用完還給av,所以變3個。第二次A+B是從av拿現成的節點來用,用完又還回去,數量沒有增加,代表節點有被重複使用<br>

### 效能測試
一般輸入100項以內,速度太快,量不出差別<br>

## 申論及開發報告
### 為什麼用環狀串列加header node
上一份作業用動態陣列,項目滿了要擴充兩倍、複製、釋放舊的。這次改用鏈結串列,新增一項只要接一個節點,不用搬資料。header node讓空的多項式也有一個節點,環狀的最後一個節點指回header,所以走訪的結束條件是`p != head`,空的、不空的都用同一個迴圈,不用另外判斷nullptr<br>
### 為什麼用available-space list
如果每次都new和delete,像A*B這種會一直產生又丟掉暫時多項式的運算,會一直跟系統要記憶體。用available-space list把不用的節點先存起來,下次要用直接拿,比較省。程式結束前再用FreeAvailable一次真的delete,避免記憶體洩漏<br>
### 為什麼Chain要多存last
一開始我只有寫first,InsertBack要從頭走到尾,後來想到之前學過linked queue有rear,所以多加了last,InsertBack就變O(1)。但是多一個指標就要小心每個會改串列的地方都要一起更新last,不然last會指到錯的地方<br>
### 迭代器
迭代器讓使用者不用知道節點長怎樣,只要會`*it`和`++it`就能走過串列,資料還是在Chain裡面,private的first不用公開。End()是最後一個節點的「下一個」,也就是nullptr,這樣for迴圈走到最後一個再`++`就剛好等於End()會停<br>
### 陣列和鏈結串列比較
|比較|動態陣列(上次)|環狀鏈結串列(這次)|
|---|---|---|
|新增一項|滿了要擴充搬資料|接一個節點|
|讀第i項|O(1)|要從頭走,O(i)|
|記憶體|只存係數指數|每項多存一個link指標|
|刪除/回收|delete[]|還給available-space list|
這份作業的運算(加、減、乘、Evaluate)都是從頭走到尾,不需要直接讀第i項,所以用鏈結串列剛好<br>
### 心得討論
這次要寫的類別比上次多很多,而且一個接一個,Chain要用ChainNode、迭代器要用ChainNode、Polynomial又要用環狀串列,剛開始都亂亂的。我是先一個一個寫、每寫完一個就用main測試,才慢慢看懂,不然全部寫完才編譯錯誤一大堆。<br>
指標的賦值我一開始常常寫反,後來發現「被改的放左邊,來源放右邊」,再畫圖看哪幾條箭頭變了,箭頭變幾條就寫幾行,就比較不會錯。像InsertBack空串列要first和last都指向新節點,不空就是`last->link = newNode; last = newNode;`,順序也不能反。<br>
解構子要先把下一個節點記起來才能delete,不然delete之後就讀不到link了。另外一開始我把Chain想成環狀,後來才分清楚Chain是直線,環狀是Polynomial才有的。<br>
operator>>我這次用AddTerm,所以不用先排序,但是輸入如果是由大到小會變成O(n^2),如果題目保證指數由大到小,其實可以直接用Attach接在最後面,會變O(n),這是之後可以改進的地方<br>
