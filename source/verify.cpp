#include "neural.h"
#include "sample.h"
using namespace net;
int scalar(const Board& b){
    int g=bucket(count(b.occ()));
    int64_t sum=nn_weights.intercept[g];
    for(int i=0;i<2;i++){
        int c=i^b.us,mask=reflect(c,b.ks(c));
        int h[D];
        for(int j=0;j<D;j++)h[j]=nn_weights.bias[j];
        U o=b.occ();
        while(o){
            int s=pop(o);
            const auto& w=nn_weights.input[feature(b.at[s],s,c,mask)];
            for(int j=0;j<D;j++)h[j]+=w[j];
        }
        for(int j=0;j<D;j++){
            int x=clamp(h[j],0,Q1);
            sum+=x*x*nn_weights.out[g][i*D+j];
        }
    }
    return clamp(material(b)+int(sum*Scale/(Q1*Q1*Q2)),-20000,20000);
}
int main(int argc,char** argv){
    initBoard();
    U seed=20261215;
    int samples=0;
    for(int i=0;i<400;i++){
        Board path[129];path[0].fen(initial);
        for(int ply=0;ply<128;ply++){
            Board& b=path[ply];
            net::stack[ply].valid=false;
            if(random64(seed)%4){
                int a=net::eval(b,ply),v=scalar(b);
                if(a!=v){cerr<<"Mismatch "<<ply<<" "<<a<<" "<<v<<endl;return 1;}
                samples++;
            }
            List l;b.gen(l);
            int n=0;
            Board next=b;
            for(Move m:l){
                Board child=b;
                if(child.play(m)&&random64(seed)%++n==0)next=child;
            }
            if(!n)break;
            path[ply+1]=next;
        }
    }
    cout<<samples<<" accumulators match scalar rebuilds"<<endl;
    if(argc<2)return 0;
    ifstream file(argv[1],ios::binary);
    Sample s;
    double err=0,mat=0,sum=0;
    int n=0;
    while(n<100000&&file.read((char*)&s,sizeof(s))){
        auto b=s.unpack();
        auto conv=[](int v){return 1./(1+exp(-v/210.));};
        double target=conv(s.score)*.73+.135*(s.outcome+1);
        double predict=conv(net::eval(b,0));
        sum+=predict-target;
        err+=pow(predict-target,2);
        mat+=pow(conv(material(b))-target,2);
        n++;
    }
    if(!n)return 2;
    cout<<n<<" samples rmse "<<sqrt(err/n)<<" material "<<sqrt(mat/n)<<" bias "<<sum/n<<endl;
}
