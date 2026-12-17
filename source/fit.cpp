#include "model.h"
#include "sample.h"
#include <random>
#include <barrier>
#include <memory>
#include <iomanip>
using namespace net;
using Timer=chrono::steady_clock;
constexpr int Hidden=(F+1)*D,Last=Hidden+2*D*Groups,Size=Last+16;
using Vec=array<float,D>;
struct alignas(64) Weights {
    float w[Size]{};
    void initialize(int seed){
        mt19937 rnd(seed);
        normal_distribution<float> noise(0,1);
        for(int i=0;i<F*D;i++)w[i]=noise(rnd)*.026f;
        for(int i=F*D;i<Hidden;i++)w[i]=.23f+noise(rnd)*.06f;
        for(int i=Hidden;i<Last;i++)w[i]=noise(rnd)*.025f;
    }
    void save(string name)const{
        ofstream file(name+".floats",ios::binary);
        file.write((const char*)w,sizeof(w));
        if(!file)throw runtime_error("saving network");
        auto q=make_unique<Quantized>();
        for(int i=0;i<F;i++)for(int j=0;j<D;j++)q->input[i][j]=lround(w[i*D+j]*Q1);
        for(int j=0;j<D;j++)q->bias[j]=lround(w[F*D+j]*Q1);
        for(int g=0;g<Groups;g++){
            for(int j=0;j<2*D;j++)q->out[g][j]=clamp<long>(lround(w[Hidden+g*D*2+j]*Q2),-127,127);
            q->intercept[g]=lround(w[Last+g]*Q1*Q1*Q2);
        }
        ofstream binary(name+".nn",ios::binary);
        binary.write((const char*)q.get(),sizeof(*q));
        if(!binary)throw runtime_error("saving quantized network");
    }
    void load(string name){
        ifstream file(name+".floats",ios::binary|ios::ate);
        auto bytes=file.tellg();
        file.seekg(0);
        if(bytes==sizeof(w))file.read((char*)w,sizeof(w));
        else if(KING_GROUPS==4&&bytes==sizeof(w)-3*768*D*sizeof(float)){
            file.read((char*)w,768*D*sizeof(float));
            for(int g=1;g<4;g++)memcpy(w+g*768*D,w,768*D*sizeof(float));
            file.read((char*)(w+F*D),(Size-F*D)*sizeof(float));
        }else throw runtime_error("wrong weight dimensions");
        if(!file)throw runtime_error("loading network");
    }
};
struct Record {
    uint16_t ids[2][32];
    int n,g;
    float base,y;
};
float sigmoid(float x){return 1.f/(1.f+expf(-x));}
float mixResult=0.27f;
inline void extract(Record& r,const Sample& s){
    int kings[2]{},sqs[32],pcs[32];
    int n=0,v=0;
    U o=s.occ;
    while(o){
        int sq=pop(o);
        int p=(s.codes[n/2]>>(4*(n%2)))&15;
        if(type(p)==K)kings[color(p)]=sq;
        v+=(s.stm==color(p)?1:-1)*basis[type(p)];
        sqs[n]=sq;pcs[n]=p;n++;
    }
    r.n=n;r.g=bucket(n);r.base=v/float(Scale);
    r.y=(1.f-mixResult)*sigmoid(s.score/210.f)+mixResult*(s.outcome+1)*.5f;
    for(int i=0;i<2;i++){
        int c=s.stm^i,m=reflect(c,kings[c]);
        for(int j=0;j<n;j++)r.ids[i][j]=feature(pcs[j],sqs[j],c,m);
    }
}
struct Stats{
    double err=0,base=0;
    int n=0;
    void add(float e,float b){n++;err+=e*e;base+=b*b;}
    void merge(const Stats& s){n+=s.n;err+=s.err;base+=s.base;}
    double rmse()const{return sqrt(err/n);}
};
struct alignas(64) Lane{
    Weights grad;
    float hidden[2][D],delta[2][D];
    Stats stats;
    template<bool train>
    void step(const Record& r,const Weights& net){
        const float* w=net.w;
        for(int c=0;c<2;c++){
            float *x=hidden[c];
            memcpy(x,w+F*D,D*sizeof(float));
            for(int j=0;j<r.n;j++){
                const float* u=w+r.ids[c][j]*D;
                for(int k=0;k<D;k++)x[k]+=u[k];
            }
        }
        int start=Hidden+r.g*D*2;
        float v=r.base+w[Last+r.g];
        for(int c=0;c<2;c++){
            float *x=hidden[c];
            float sum=0;
            for(int k=0;k<D;k++){
                x[k]=clamp(x[k],0.f,1.f);
                sum+=x[k]*x[k]*w[start+c*D+k];
            }
            v+=sum;
        }
        float prob=sigmoid(v*(Scale/210.f)),e=prob-r.y;
        stats.add(e,sigmoid(r.base*(Scale/210.f))-r.y);
        if(!train)return;
        float d=e*prob*(1-prob)*4;
        grad.w[Last+r.g]+=d;
        for(int c=0;c<2;c++){
            float *x=hidden[c],*dx=delta[c];
            for(int k=0;k<D;k++){
                grad.w[start+c*D+k]+=d*x[k]*x[k];
                float deriv=x[k]<1.f?2*x[k]:0;
                dx[k]=d*w[start+c*D+k]*deriv;
                grad.w[F*D+k]+=dx[k];
            }
            for(int j=0;j<r.n;j++){
                float *g=grad.w+r.ids[c][j]*D;
                for(int k=0;k<D;k++)g[k]+=dx[k];
            }
        }
    }
};
Weights netw,m1,m2;
constexpr int Batch=8192;
vector<unique_ptr<Lane>> lanes;
vector<Sample> dataSet,valid;
void updateWeights(int lo,int hi,float rate,int n){
    for(auto& lane:lanes){
        if(lane==lanes[0])continue;
        for(int j=lo;j<hi;j++)lanes[0]->grad.w[j]+=lane->grad.w[j];
    }
    float scale=1.f/n;
    for(int j=lo;j<hi;j++){
        float g=lanes[0]->grad.w[j]*scale;
        m1.w[j]=.9f*m1.w[j]+.1f*g;
        m2.w[j]=.999f*m2.w[j]+.001f*g*g;
        netw.w[j]=clamp(netw.w[j]-rate*m1.w[j]/(sqrtf(m2.w[j])+1e-8f),-1.96f,1.96f);
    }
}
void readData(vector<Sample>& dst,int first,int last,int cap){
    for(int i=first;i<=last;i++){
        string fn="source/build/self"+to_string(i)+".bin";
        ifstream in(fn,ios::binary|ios::ate);
        if(!in)throw runtime_error("missing "+fn);
        int n=min<int64_t>(cap,int64_t(in.tellg())/sizeof(Sample));
        size_t offset=dst.size();dst.resize(offset+n);
        in.seekg(0);
        in.read((char*)&dst[offset],size_t(n)*sizeof(Sample));
        if(!in)throw runtime_error("read "+fn);
    }
}
int main(int argc,char **argv){
    if(argc<9){cout<<"fit first last cap epochs threads lr target seed [resume] [outcome]"<<endl;return 1;}
    int first=atoi(argv[1]),last=atoi(argv[2]),cap=atoi(argv[3]),epochs=atoi(argv[4]),threads=atoi(argv[5]);
    float initialRate=atof(argv[6]);string target=argv[7];int seed=atoi(argv[8]);
    if(argc>9&&string(argv[9])!="-")netw.load(argv[9]);else netw.initialize(seed);
    if(argc>10)mixResult=atof(argv[10]);
    readData(dataSet,first,last,cap);
    size_t n=dataSet.size();
    if(n<20000)return 2;
    int nvalid=min<size_t>(n/20,100000);
    valid.assign(dataSet.end()-nvalid,dataSet.end());dataSet.resize(n-nvalid);
    n=dataSet.size();
    cout<<n<<" train "<<nvalid<<" test "<<D<<" wide "<<threads<<" threads"<<endl;
    vector<thread> workers;
    barrier sync(threads);
    for(int i=0;i<threads;i++)lanes.push_back(make_unique<Lane>());
    auto started=Timer::now();
    for(int id=0;id<threads;id++)workers.emplace_back([&,id](){
        Lane& lane=*lanes[id];
        mt19937 rnd(seed+id);
        int batch=0;
        Record row{};
        int lo=((Size/16)*id/threads)*16,hi=((Size/16)*(id+1)/threads)*16;
        for(int epoch=1;epoch<=epochs;epoch++){
            auto start=Timer::now();
            if(!id)shuffle(dataSet.begin(),dataSet.end(),rnd);
            lane.stats={};
            sync.arrive_and_wait();
            for(size_t i=0;i+Batch<=n;i+=Batch){
                batch++;
                memset(lane.grad.w,0,sizeof(lane.grad.w));
                for(int j=Batch*id/threads;j<Batch*(id+1)/threads;j++){
                    extract(row,dataSet[i+j]);
                    lane.step<true>(row,netw);
                }
                float fraction=(epoch-1+double(i)/n)/epochs;
                float sched=0.08f+0.92f*(0.5f+0.5f*cosf(3.14159f*fraction));
                float lr=initialRate*sched*sqrtf(1-powf(.999f,batch))/(1-powf(.9f,batch));
                sync.arrive_and_wait();
                updateWeights(lo,hi,lr,Batch);
                sync.arrive_and_wait();
            }
            sync.arrive_and_wait();
            if(!id){
                if constexpr(KING_GROUPS==4){
                    // Keep the rarely seen squares close to the shared prior.
                    for(int k=0;k<768*D;k++){
                        float mean=0;
                        for(int g=0;g<4;g++)mean+=netw.w[k+g*768*D]*0.25f;
                        for(int g=0;g<4;g++){
                            float& f=netw.w[k+g*768*D];
                            f+=0.07f*(mean-f);
                        }
                    }
                }
                Stats tr{};
                for(auto& p:lanes)tr.merge(p->stats);
                lane.stats={};
                for(const Sample& s:valid){
                    extract(row,s);lane.step<false>(row,netw);
                }
                auto now=Timer::now();
                double secs=chrono::duration<double>(now-start).count();
                cout<<fixed<<setprecision(6)<<"epoch "<<epoch<<" train "<<tr.rmse()<<" valid "<<lane.stats.rmse()
                    <<" baseline "<<sqrt(lane.stats.base/lane.stats.n)<<" seconds "<<setprecision(1)<<secs
                    <<" total "<<chrono::duration<double>(now-started).count()<<" rows/s "<<int(n/secs)<<endl;
                netw.save(target);
            }
            sync.arrive_and_wait();
        }
    });
    for(auto& t:workers)t.join();
}
