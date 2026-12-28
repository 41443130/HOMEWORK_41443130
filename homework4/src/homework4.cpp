#include<iostream>
#include <algorithm>
#include <sstream>
using namespace std;
class Triple
{
    public:
    int row,col,value;
};
class Matrix;
class MatrixNode//串列中的一個節點
{
    friend class Matrix;
    friend istream& operator>>(istream&,Matrix&);
    //istream&（第一個參數：輸入來源，例如cin,Matrix&要被填入資料的矩陣
    friend ostream& operator<<(ostream&,const Matrix&);
    private:
    MatrixNode *down,*right;//同一行,同一列的下一個節點
    static MatrixNode *av;//可用空間串列,所有節點共用
    bool head;//true代表列/行的header node
    union//讓多個成員共用同一個記憶體
    {
        MatrixNode *next;//header用:指向下一個header
        Triple triple;//非零項和H用:列,行,值
    };
    MatrixNode(bool,Triple*);//constructor
    static MatrixNode* GetNode(bool b,Triple *t)//拿一個節點
    {
        MatrixNode *x;
        if(av){x=av;av=av->right;}//av有節點就拿來用
        else x=new MatrixNode(b,t);//沒有才new
        x->head=b;//舊節點要重新設定
        if(b){x->right=x->down=x->next=x;}
        else x->triple=*t;
        return x;
    }
};
MatrixNode *MatrixNode::av=0;
MatrixNode::MatrixNode(bool b,Triple *t)//constructor
{
    head=b;
    if(b){right=down=this;}//b是true表示建立header,this這個節點自己的位置,先讓down指向自己,再讓right指向自己
    //=>如果建立header就指向自己
    else triple=*t;//如果不是建立header就存進t
}
class Matrix
{
    friend istream&operator>>(istream&,Matrix&);
    friend ostream&operator<<(ostream&,const Matrix&);
    public:
    Matrix(){headnode=0;}//一開始沒有節點
    ~Matrix();//destructor
    Matrix(const Matrix& a);//copy constructor
    Matrix& operator=(const Matrix& a);//指定運算子
    Matrix operator+(const Matrix& b) const;
    Matrix operator-(const Matrix& b) const;
    Matrix operator*(const Matrix& b) const;
    Matrix Transpose() const;//轉換
    private:
    MatrixNode*headnode;//指向總header H
};
istream& operator>>(istream& is,Matrix&matrix)
{
    Triple s;
    is>>s.row>>s.col>>s.value;//列數,行數,非零項數
    int p=max(s.row,s.col);//需要幾個header
    matrix.headnode=MatrixNode::GetNode(false,&s);
    //建立總header H;false代表不是列/行header,所以會存入s
    if(p==0){matrix.headnode->right=matrix.headnode;return is;}//是0*0:H就指向自己,直接結束
    MatrixNode **head=new MatrixNode*[p];//暫時的指標陣列,存p個header的位址
    for(int i=0;i<p;i++)//逐一建立header
    {
        head[i]=MatrixNode::GetNode(true,0);//建立第i個header,true代表是header
        head[i]->next=head[i];//next暫時記行的最後節點,一開始是自己
    }
    int currentRow=0;//目前正在串第幾列
    MatrixNode*last=head[0];//目前這一列的最後一個節點
    for(int i=0;i<s.value;i++)//讀入s.value個非零項
    {
        Triple t;//暫存一個非零項
        is>>t.row>>t.col>>t.value;//讀入列,行,值
        if(t.row>currentRow)//如果換到後面的列
        {
            last->right=head[currentRow];//舊的列接回自己的header,形成環
            currentRow=t.row;//更新目前的列
            last=head[currentRow];//從新列的header開始接
        }//換列處理結束
        last=last->right=MatrixNode::GetNode(false,&t);//建立新節點,接到列尾,last移到它
        head[t.col]->next=head[t.col]->next->down=last;//接到該行尾端,並更新行尾
    }//非零項讀完
    last->right=head[currentRow];//接回最後一列
    for(int i=0;i<s.col;i++) head[i]->next->down=head[i];//每一行的尾端接回header
    for(int i=0;i<p-1;i++) head[i]->next=head[i+1];//用next把header依序串起
    head[p-1]->next=matrix.headnode;//最後一個header接回總header H
    matrix.headnode->right=head[0];//H指向第一個header
    delete [] head;//刪掉暫時陣列,節點本身還在
    return is;
}
ostream& operator<<(ostream& os,const Matrix& matrix)//(b)
{
    Triple s=matrix.headnode->triple;//從H取出大小
    os<<s.row<<" "<<s.col<<" "<<s.value<<endl;
    MatrixNode *h=matrix.headnode->right;//第0列的header
    for(int i=0;i<s.row;i++)//一列一列走
    {
        for(MatrixNode *x=h->right;x!=h;x=x->right)//走完這一列
            os<<x->triple.row<<" "<<x->triple.col<<" "<<x->triple.value<<endl;
        h=h->next;//下一列
    }
    return os;
}
Matrix::~Matrix()//(e)
{
    if(!headnode)return;//沒有節點
    MatrixNode *x=headnode->right;
    headnode->right=MatrixNode::av;//回收H
    MatrixNode::av=headnode;
    while(x!=headnode)//一次回收一整列
    {
        MatrixNode *y=x->right;//第一個非零項
        x->right=MatrixNode::av;//這列的尾端本來就指向x,所以整串接上av
        MatrixNode::av=y;
        x=x->next;//下一列
    }
    headnode=0;
}
Matrix::Matrix(const Matrix& a)//(c)複製建構子
{
    headnode=0;
    if(!a.headnode)return;//a是空的
    Triple s=a.headnode->triple;
    int p=max(s.row,s.col);
    headnode=MatrixNode::GetNode(false,&s);
    if(p==0){headnode->right=headnode;return;}
    MatrixNode **head=new MatrixNode*[p];
    for(int i=0;i<p;i++) head[i]=MatrixNode::GetNode(true,0);
    MatrixNode *h=a.headnode->right;//a的第0列
    for(int i=0;i<s.row;i++)
    {
        MatrixNode *last=head[i];
        for(MatrixNode *x=h->right;x!=h;x=x->right)//走a的這一列
        {
            int c=x->triple.col;
            last=last->right=MatrixNode::GetNode(false,&x->triple);//接到列
            head[c]->next=head[c]->next->down=last;//接到行
        }
        last->right=head[i];//這一列接成環
        h=h->next;
    }
    for(int i=0;i<s.col;i++) head[i]->next->down=head[i];//行接成環
    for(int i=0;i<p-1;i++) head[i]->next=head[i+1];//串header
    head[p-1]->next=headnode;
    headnode->right=head[0];
    delete [] head;
}
Matrix& Matrix::operator=(const Matrix& a)//(d)
{
    if(this!=&a)//避免 a=a
    {
        Matrix temp(a);//先用copy constructor複製一份
        MatrixNode *old=headnode;
        headnode=temp.headnode;//接收新的複本
        temp.headnode=old;//舊節點交給temp
    }//temp在這裡結束,destructor自動回收舊節點
    return *this;//讓c=b=a可以連寫
}
Matrix Matrix::operator+(const Matrix& b) const//(f) 回傳 *this + b,不改到原本兩個矩陣
{
    Triple s=headnode->triple,t=b.headnode->triple;//取出A和B的大小
    Matrix result;//存放相加結果
    if(s.row!=t.row||s.col!=t.col){cout<<"大小不同"<<endl;return result;}//大小不同不能相加,回傳空矩陣
    stringstream data;//暫存結果的非零項
    int count=0;//結果有幾個非零項
    MatrixNode *ha=headnode->right,*hb=b.headnode->right;//A和B第0列的header
    for(int i=0;i<s.row;i++)//一列一列處理
    {
        MatrixNode *x=ha->right,*y=hb->right;//x,y是這一列的第一個非零項
        while(x!=ha||y!=hb)//只要有一邊還沒走完
        {
            int col,value;//這次結果的行號和值
            if(y==hb||(x!=ha&&x->triple.col<y->triple.col))//B走完了,或A的行號較小:抄A
            {
                col=x->triple.col; value=x->triple.value; x=x->right;//記下後,x往右
            }
            else if(x==ha||y->triple.col<x->triple.col)//A走完了,或B的行號較小:抄B
            {
                col=y->triple.col; value=y->triple.value; y=y->right;//記下後,y往右
            }
            else//行號相同,相加
            {
                col=x->triple.col; value=x->triple.value+y->triple.value;//兩值相加
                x=x->right; y=y->right;//兩邊都往右
            }
            if(value!=0){data<<i<<" "<<col<<" "<<value<<" ";count++;}//不是0才記錄
        }
        ha=ha->next; hb=hb->next;//兩邊都換下一列
    }
    stringstream in;//做出和鍵盤輸入一樣格式的資料
    in<<s.row<<" "<<s.col<<" "<<count<<" "<<data.str();//大小,非零項數,所有非零項
    in>>result;//用(a)的 >> 建立串列
    return result;//回傳結果
}
Matrix Matrix::operator-(const Matrix& b) const//(g)
{
    Triple s=headnode->triple,t=b.headnode->triple;
    Matrix result;
    if(s.row!=t.row||s.col!=t.col){cout<<"大小不同"<<endl;return result;}
    stringstream data;
    int count=0;
    MatrixNode *ha=headnode->right,*hb=b.headnode->right;
    for(int i=0;i<s.row;i++)
    {
        MatrixNode *x=ha->right,*y=hb->right;
        while(x!=ha||y!=hb)
        {
            int col,value;
            if(y==hb||(x!=ha&&x->triple.col<y->triple.col))//只有A
            {
                col=x->triple.col; value=x->triple.value; x=x->right;
            }
            else if(x==ha||y->triple.col<x->triple.col)//只有B,要變號
            {
                col=y->triple.col; value=-y->triple.value; y=y->right;
            }
            else//兩邊都有,A-B
            {
                col=x->triple.col; value=x->triple.value-y->triple.value;
                x=x->right; y=y->right;
            }
            if(value!=0){data<<i<<" "<<col<<" "<<value<<" ";count++;}
        }
        ha=ha->next; hb=hb->next;
    }
    stringstream in;
    in<<s.row<<" "<<s.col<<" "<<count<<" "<<data.str();
    in>>result;
    return result;
}
Matrix Matrix::operator*(const Matrix& b) const//(h)
{
    Triple s=headnode->triple,t=b.headnode->triple;
    Matrix result;
    if(s.col!=t.row){cout<<"不能相乘"<<endl;return result;}//A的行數要等於B的列數
    stringstream data;
    int count=0;
    MatrixNode *ha=headnode->right;//A第0列
    for(int i=0;i<s.row;i++)
    {
        MatrixNode *hb=b.headnode->right;//B第0行
        for(int j=0;j<t.col;j++)
        {
            MatrixNode *x=ha->right,*y=hb->down;
            int sum=0;
            while(x!=ha&&y!=hb)//有一邊走完就停
            {
                if(x->triple.col<y->triple.row) x=x->right;//A往右追
                else if(x->triple.col>y->triple.row) y=y->down;//B往下追
                else//位置對上了,相乘後累加
                {
                    sum+=x->triple.value*y->triple.value;
                    x=x->right; y=y->down;
                }
            }
            if(sum!=0){data<<i<<" "<<j<<" "<<sum<<" ";count++;}
            hb=hb->next;//B下一行
        }
        ha=ha->next;//A下一列
    }
    stringstream in;
    in<<s.row<<" "<<t.col<<" "<<count<<" "<<data.str();//結果大小:A的列×B的行
    in>>result;
    return result;
}
Matrix Matrix::Transpose() const//(i)
{
    Triple s=headnode->triple;
    stringstream in;
    in<<s.col<<" "<<s.row<<" "<<s.value<<" ";//列數和行數互換
    MatrixNode *h=headnode->right;//第0行的header
    for(int j=0;j<s.col;j++)//一行一行走
    {
        for(MatrixNode *x=h->down;x!=h;x=x->down)//往下走完這一行
            in<<j<<" "<<x->triple.row<<" "<<x->triple.value<<" ";//行、列交換
        h=h->next;//下一行
    }
    Matrix result;
    in>>result;//建立新矩陣
    return result;
}
int main()
{
    Matrix a,b;
    cin>>a>>b;//(a) 輸入
    cout<<"A"<<endl<<a;//(b) 輸出
    cout<<"B"<<endl<<b;

    Matrix c(a);//(c) 複製建構子
    cout<<"C(copy A)"<<endl<<c;

    Matrix d;
    d=b;//(d) 指定運算子
    cout<<"D=B"<<endl<<d;

    cout<<"A+B"<<endl<<a+b;//(f) 加法
    cout<<"A-B"<<endl<<a-b;//(g) 減法
    cout<<"A*B"<<endl<<a*b;//(h) 乘法
    cout<<"Transpose A"<<endl<<a.Transpose();//(i) 轉置
}//(e) 結束時自動呼叫destructor