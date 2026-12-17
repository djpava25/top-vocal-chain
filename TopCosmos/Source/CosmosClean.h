#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <limits>
#include <vector>

// Motor de limpieza de Top Cosmos: el mismo motor de Vox Clean (AnalogHM), espectral con piso de ruido
// aprendido solo (minimos por cubetas), modos RUIDO y SALA. Copiado de VoxClean/Clean.h; aqui se le agrega
// la medicion de cuanto ruido se quita.
namespace cosmosclean
{
constexpr double pi=3.14159265358979323846;
struct Settings { float atten=.45f, ambience=.30f; bool room=false; };

// Constantes del motor (ajustadas con las mediciones de la referencia elegida por el usuario)
struct Tuning
{
    float depthNoise=34.f, expNoise=1.2f;      // dB maximos de reduccion en modo NOISE con Atten 100
    float depthRoom=40.f, expRoom=.8f;         // dB maximos en modo ROOM
    float ceiling1k=-79.5f, slopeLow=7.f, slopeHigh=6.f, ceilingSoft=2.f, ceilingFlatHz=2500.f;
    float quietest=-100.f, quietSoft=2.f;      // lo que ya es inaudible (muy bajo) se deja quieto
    float highCorner=2800.f, highOrder=2.5f;    // los agudos se tocan poco (deja el aire)
    float unknownLevel=-120.f;                  // por debajo de esto no habia ruido: lo aprende rapido // techo: lo que suena mas fuerte no es ruido
    float roomHighDrop=2.5f;                    // en ROOM el techo baja en los agudos (deja el aire)
    float lowCorner=90.f;                       // menos reduccion en los graves profundos
    float roomLowCorner=85.f;
    float riseDbPerSecond=1.5f;                 // si algo sube mucho de golpe (nota larga, golpe) el piso sube despacio
    float riseFastDbPerSecond=8.f;              // si sube poco (el ruido cambia un poco) lo sigue rapido
    float riseSlowGap=12.f, riseFastGap=6.f;
    float recoverDbPerSecond=40.f, memoryDropDbPerSecond=.5f; // tras un hueco muy bajo (fade, cola) vuelve rapido al ruido de siempre
    float acquireSeconds=3.f;                   // al principio aprende rapido (sin limite de subida)
    float kneeLow=7.f, kneeHigh=25.f, decisionSeconds=.02f; // por debajo de kneeLow dB sobre el ruido: reduccion completa; por encima de kneeHigh: nada
    float ambienceGlobal=.08f, nearVoice=.4f, ambienceNear=.45f, activitySeconds=.5f;
    float openSeconds=.02f, closeSeconds=.025f;
    // techo relativo a la voz: si la voz esta muy por encima del ruido (grabacion con buena distancia voz/ruido),
    // un piso mas alto tambien es ruido. Sube el techo liftPerDb por cada dB de distancia por encima de liftStart.
    float liftStart=35.f, liftPerDb=0.f, liftMax=14.f, voiceFallDbPerSecond=1.f;
    float liftHigh=0.f;                         // con el techo subido al maximo, cuanto se abren tambien los agudos (0 = nada, 1 = igual que los medios)
    // modo RUIDO con la voz muy por encima del ruido (grabacion limpia): las pausas se limpian mas a fondo y tambien los agudos
    float ctxWindowSeconds=4.f, ctxGlideSeconds=.25f;                 // nivel de las pausas: lo mas bajo de los ultimos segundos
    float ctxStart=36.f, ctxRange=4.f, ctxHighCorner=3000.f, ctxHighOrder=2.f, ctxHigh=0.f, ctxDepth=0.f, ctxNear=0.f;
};

class Cleaner
{
public:
    static constexpr int displayBands=72;
    struct Display { std::array<float,displayBands> input{},noise{},atten{}; };
    bool frameDone=false;
    Display display{};
    Tuning tune{};
    void prepare(double sr, int channelCount)
    {
        sampleRate=sr; channels=std::clamp(channelCount,1,2);
        size=sr<=52000?1024:(sr<=104000?2048:4096);
        hop=size/4; bins=size/2+1; ringMask=size-1;
        sample=0; frame=0; inEnergy=outEnergy=0; bucket=0; bucketAge=0; activeFrames=0; wakeFrames=1<<20; silentRun=0; activity=0; frameDone=false; display={};
        buckets={};
        for(auto& b:buckets)b.assign(size_t(bins),infinity);
        shortPower.assign(size_t(bins),0); floor.assign(size_t(bins),0); previousGain.assign(size_t(bins),1);
        power.assign(size_t(bins),0); decision.assign(size_t(bins),0); recent.assign(size_t(bins),0); immediate.assign(size_t(bins),0); mask.assign(size_t(bins),1);
        ceilingNoise.assign(size_t(bins),0); ceilingRoom.assign(size_t(bins),0);
        lowNoise.assign(size_t(bins),0); lowRoom.assign(size_t(bins),0); highWeight.assign(size_t(bins),0); highWeightCtx.assign(size_t(bins),0);
        window.resize(size_t(size)); roots.resize(size_t(size/2)); reorder.resize(size_t(size));
        for(int i=0;i<size;++i)
        {
            window[size_t(i)]=float(std::sqrt(.5-.5*std::cos(2*pi*i/size)));
            unsigned val=unsigned(i),rev=0;
            for(int len=size;len>1;len/=2){rev=(rev<<1)|(val&1u);val>>=1;}
            reorder[size_t(i)]=int(rev);
        }
        for(int i=0;i<size/2;++i)roots[size_t(i)]=std::polar(1.f,float(-2*pi*i/size));
        for(int ch=0;ch<2;++ch)
        {
            audio[ch].assign(size_t(size),0); ola[ch].assign(size_t(size),0);
            fft[ch].assign(size_t(size),{});
        }
        smoothPower=coefficient(.032); decide=coefficient(tune.decisionSeconds); noiseFall=coefficient(.075); acquire=coefficient(.03);
        gainOpen=coefficient(tune.openSeconds); gainClose=coefficient(tune.closeSeconds);
        activityDecay=float(std::exp(-hop/(sampleRate*tune.activitySeconds)));
        voiceDb=-200.f; lift=0.f; ctx=0.f; pauseDb=200.f; ctxGlide=coefficient(tune.ctxGlideSeconds); pauseBuckets.fill(200.f); pauseBucket=0; pauseAge=0;
        pauseFrames=std::max(1,int(tune.ctxWindowSeconds/float(pauseBuckets.size())*sampleRate/hop)); voiceFall=float(tune.voiceFallDbPerSecond*double(hop)/sampleRate); liftGlide=coefficient(1.0);
        riseSlow=float(tune.riseDbPerSecond*double(hop)/sampleRate); riseFast=float(tune.riseFastDbPerSecond*double(hop)/sampleRate);
        recoverStep=float(std::pow(10.,tune.recoverDbPerSecond*double(hop)/sampleRate/10.)); memoryDrop=float(std::pow(10.,-tune.memoryDropDbPerSecond*double(hop)/sampleRate/10.));
        acquireFrames=int(tune.acquireSeconds*sampleRate/hop); quickFrames=int(.6*sampleRate/hop); quickBucket=std::max(1,int(.05*sampleRate/hop));
        framesPerBucket=std::max(1,int(std::round(.19*sampleRate/hop)));
        // potencia del motor -> nivel por banda de referencia (densidad en dB + 12.45)
        levelOffset=float(-10*std::log10((size/2.)*(sampleRate/2.))+12.45);
        silence=float((size/2.)*bins*1.e-12);
        lowest=float(std::pow(10.,(-150.-levelOffset)/10.)); unknown=float(std::pow(10.,(tune.unknownLevel-levelOffset)/10.));
        for(int k=0;k<bins;++k)
        {
            const double f=std::max(10.,k*sampleRate/size), octaves=std::log2(std::min(f,double(tune.ceilingFlatHz))/1000.);
            const double c=tune.ceiling1k-(octaves<0?tune.slopeLow:tune.slopeHigh)*octaves;
            ceilingNoise[size_t(k)]=float(c);
            ceilingRoom[size_t(k)]=float(c-tune.roomHighDrop*std::clamp(std::log2(f/350.),0.,1.));
            lowNoise[size_t(k)]=float(1/(1+std::pow(tune.lowCorner/f,2)));
            lowRoom[size_t(k)]=float(1/(1+std::pow(tune.roomLowCorner/f,1.5)));
            highWeight[size_t(k)]=float(1/(1+std::pow(f/tune.highCorner,double(tune.highOrder))));
            highWeightCtx[size_t(k)]=float(1/(1+std::pow(f/tune.ctxHighCorner,double(tune.ctxHighOrder))));
        }
        for(int j=0;j<displayBands;++j)
            visualBins[size_t(j)]=std::clamp(int(std::round(45*std::pow(std::min(19000.,sr*.47)/45.,double(j)/(displayBands-1))*size/sr)),1,bins-1);
    }
    int latency() const {return size;}
    // energia antes y despues de limpiar desde la ultima lectura (para el medidor "ruido quitado")
    double inEnergy=0,outEnergy=0;
    void takeEnergy(double& in,double& out){in=inEnergy;out=outEnergy;inEnergy=outEnergy=0;}
    void tick(float& l,float& r,float wet,const Settings& settings)
    {
        const auto i=size_t(sample&ringMask);
        const float originalL=audio[0][i],originalR=audio[1][i];
        audio[0][i]=std::isfinite(l)?l:0; audio[1][i]=std::isfinite(r)?r:0;
        l=originalL+(ola[0][i]-originalL)*wet;
        r=channels==1?l:originalR+(ola[1][i]-originalR)*wet;
        inEnergy+=double(originalL)*originalL+double(originalR)*originalR; outEnergy+=double(l)*l+double(r)*r;
        ola[0][i]=ola[1][i]=0;
        if((++sample%hop)==0) process(settings);
    }
private:
    using Complex=std::complex<float>;
    static constexpr float infinity=std::numeric_limits<float>::infinity();
    double sampleRate=48000;
    int channels=2,size=1024,hop=256,bins=513,ringMask=1023,bucket=0,bucketAge=0,framesPerBucket=36,acquireFrames=66,quickFrames=112,quickBucket=9;
    long long activeFrames=0,wakeFrames=1<<20,silentRun=0;
    unsigned long long sample=0,frame=0;
    float smoothPower=0,decide=0,noiseFall=0,acquire=0,gainOpen=0,gainClose=0,activityDecay=0,riseSlow=0,riseFast=0,recoverStep=1,memoryDrop=1,activity=0;
    float voiceDb=-200.f,lift=0.f,voiceFall=0.f,liftGlide=0.f,ctx=0.f,pauseDb=200.f;
    float ctxGlide=0.f; std::array<float,8> pauseBuckets{}; int pauseBucket=0,pauseAge=0,pauseFrames=1;
    float levelOffset=0,silence=0,lowest=0,unknown=0;
    std::array<std::vector<float>,2> audio,ola;
    std::array<std::vector<Complex>,2> fft;
    std::array<std::vector<float>,10> buckets;
    std::vector<float> window,shortPower,decision,floor,recent,previousGain,power,immediate,mask,ceilingNoise,ceilingRoom,lowNoise,lowRoom,highWeight,highWeightCtx;
    std::vector<Complex> roots;
    std::vector<int> reorder;
    std::array<int,displayBands> visualBins{};
    float coefficient(double seconds) const {return float(-std::expm1(-hop/(sampleRate*seconds)));}
    void transform(std::vector<Complex>& data,bool inverse) const
    {
        for(int i=0;i<size;++i)
        {
            const int j=reorder[size_t(i)];
            if(i<j)std::swap(data[size_t(i)],data[size_t(j)]);
        }
        for(int span=2;span<=size;span*=2)
        {
            const int stride=size/span;
            for(int k=0;k<span/2;++k)
            {
                const auto root=roots[size_t(k*stride)];
                const auto scalar=inverse?std::conj(root):root;
                for(int base=k;base<size;base+=span)
                {
                    auto& low=data[size_t(base)]; auto& high=data[size_t(base+span/2)];
                    const auto offset=high*scalar;
                    high=low-offset;low+=offset;
                }
            }
        }
    }
    void process(const Settings& s)
    {
        for(int ch=0;ch<channels;++ch)
        {
            for(int i=0;i<size;++i)
                fft[ch][size_t(i)]={audio[ch][size_t((sample+i)&ringMask)]*window[size_t(i)],0};
            transform(fft[ch],false);
        }
        const auto strength=std::clamp(s.atten,0.f,1.f), air=std::clamp(s.ambience,0.f,1.f);
        float total=0;
        for(int k=0;k<bins;++k)
        {
            const auto i=size_t(k);
            const float a=std::norm(fft[0][i]), b=channels>1?std::norm(fft[1][i]):a;
            power[i]=.5f*(a+b); total+=power[i];
        }
        // en silencio digital (entre clips) el piso de ruido se queda quieto: no hay que volver a aprenderlo
        const bool silent=total<silence;
        float foreground=0,noise=0;
        if(silent) ++silentRun;
        else
        {
            if(silentRun>=2 && activeFrames>0)
            {
                // vuelve el audio despues de silencio digital: olvida los minimos viejos y parte del ruido de siempre
                for(auto& b:buckets)std::fill(b.begin(),b.end(),infinity);
                for(int k=0;k<bins;++k)floor[size_t(k)]=std::max(floor[size_t(k)],recent[size_t(k)]);
                wakeFrames=0;bucketAge=0;
            }
            silentRun=0;++wakeFrames;
            ++activeFrames;
            const bool acquiring=activeFrames<=acquireFrames;
            const int k0=std::max(1,int(150*size/sampleRate)), k1=std::min(bins-1,int(5000*size/sampleRate));
            for(int k=k0;k<=k1;++k){foreground+=power[size_t(k)];noise+=floor[size_t(k)];}
            const bool quick=activeFrames<quickFrames || wakeFrames<quickFrames;
            const int used=quick?1:(acquiring?3:int(buckets.size()));
            float lowSum=0;
            for(int k=k0;k<=k1;++k)
            {
                float lower=infinity;
                for(int b=0;b<used;++b)lower=std::min(lower,buckets[size_t((bucket+int(buckets.size())-b)%int(buckets.size()))][size_t(k)]);
                lowSum+=std::isfinite(lower)?lower*(quick?1.2f:2.1f):power[size_t(k)];
            }
            // cuadro de solo ruido: no esta muy por encima del minimo reciente (no es voz)
            const bool noiseOnly=!acquiring && foreground<=3.f*lowSum;
            for(int k=0;k<bins;++k)
            {
                const auto i=size_t(k);
                auto& averaged=shortPower[i];
                if(activeFrames==1) averaged=power[i]; else averaged+=smoothPower*(power[i]-averaged);
                auto& minimum=buckets[size_t(bucket)][i]; minimum=std::min(minimum,averaged);
                float lower=infinity;
                for(int b=0;b<used;++b)lower=std::min(lower,buckets[size_t((bucket+int(buckets.size())-b)%int(buckets.size()))][i]);
                const float candidate=lower*(quick?1.2f:2.1f);
                auto& estimated=floor[i];
                if(acquiring) estimated+=(candidate-estimated)*acquire;
                else if(candidate>estimated)
                {
                    const float base=std::max(estimated,lowest);
                    if(base<unknown) estimated=std::min(candidate,base*recoverStep*recoverStep);
                    else if(base<recent[i]) estimated=std::min({candidate,recent[i],base*recoverStep});
                    else
                    {
                        const float gap=10.f*std::log10(candidate/base);
                        const float blend=std::clamp((tune.riseSlowGap-gap)/(tune.riseSlowGap-tune.riseFastGap),0.f,1.f);
                        estimated=std::min(candidate,base*std::pow(10.f,.1f*(riseSlow+(riseFast-riseSlow)*blend)));
                    }
                }
                else estimated+=(candidate-estimated)*noiseFall;
                recent[i]=noiseOnly?std::max(recent[i]*memoryDrop,estimated):recent[i]*memoryDrop;
            }
            if(++bucketAge>=((activeFrames<quickFrames || wakeFrames<quickFrames)?quickBucket:framesPerBucket))
            {
                bucketAge=0;bucket=(bucket+1)%int(buckets.size());
                std::fill(buckets[size_t(bucket)].begin(),buckets[size_t(bucket)].end(),infinity);
            }
        }
        // voz reciente: Ambience deja respirar el ambiente cerca de la voz
        if(!silent && wakeFrames>=quickFrames && activeFrames>=quickFrames && foreground>6.f*noise) activity=1; else activity*=activityDecay;
        // distancia voz / ruido (150 Hz-5 kHz): la voz se recuerda y baja despacio
        if(!silent)
        {
            voiceDb-=voiceFall;
            if(activity>=1.f) voiceDb=std::max(voiceDb,10.f*std::log10(foreground+1.e-30f));
            const float gap=voiceDb-10.f*std::log10(noise+1.e-30f);
            const float want=std::clamp((gap-tune.liftStart)*tune.liftPerDb,0.f,tune.liftMax);
            lift+=(want-lift)*liftGlide;
            // distancia voz / pausas reales (lo mas bajo reciente, medido directo): asi un ruido que aparece de golpe no cuenta como grabacion limpia
            const float frameDb=10.f*std::log10(foreground+1.e-30f);
            auto& pb=pauseBuckets[size_t(pauseBucket)]; pb=std::min(pb,frameDb);
            pauseDb=*std::min_element(pauseBuckets.begin(),pauseBuckets.end());
            if(++pauseAge>=pauseFrames){pauseAge=0;pauseBucket=(pauseBucket+1)%int(pauseBuckets.size());pauseBuckets[size_t(pauseBucket)]=200.f;}
            const float wantCtx=s.room?0.f:std::clamp((voiceDb-pauseDb-tune.ctxStart)/std::max(tune.ctxRange,.1f),0.f,1.f);
            ctx+=(wantCtx-ctx)*ctxGlide;
        }
        const float depthMax=s.room?tune.depthRoom*std::pow(strength,tune.expRoom):tune.depthNoise*std::pow(strength,tune.expNoise);
        const float space=(1-tune.ambienceGlobal*air)*(1-(tune.nearVoice*(1-tune.ctxNear*ctx)+tune.ambienceNear*std::sqrt(air))*activity);
        const float ctxDeep=1+tune.ctxDepth*ctx, ctxHi=tune.ctxHigh*ctx;
        const auto& ceiling=s.room?ceilingRoom:ceilingNoise;
        const auto& low=s.room?lowRoom:lowNoise;
        for(int k=0;k<bins;++k)
        {
            const auto i=size_t(k);
            const float level=10.f*std::log10(floor[i]+1.e-30f)+levelOffset;
            const float allow=1.f/(1.f+std::exp((level-ceiling[i]-lift)/tune.ceilingSoft))/(1.f+std::exp((tune.quietest-level)/tune.quietSoft));
            float hw=highWeight[i]+(1.f-highWeight[i])*tune.liftHigh*(tune.liftMax>0?lift/tune.liftMax:0.f);
            hw+=(std::max(hw,highWeightCtx[i])-hw)*ctxHi;
            const float depth=depthMax*ctxDeep*low[i]*hw*allow*space;
            const float spread=(power[size_t(std::max(0,k-2))]+2*power[size_t(std::max(0,k-1))]+3*power[i]
                               +2*power[size_t(std::min(bins-1,k+1))]+power[size_t(std::min(bins-1,k+2))])*(1.f/9.f);
            auto& smooth=decision[i]; smooth=silent?smooth:(activeFrames==1?spread:smooth+decide*(spread-smooth));
            const float above=10.f*std::log10((smooth+1.e-30f)/(floor[i]+1.e-30f));
            const float open=std::clamp((above-tune.kneeLow)/(tune.kneeHigh-tune.kneeLow),0.f,1.f);
            immediate[i]=std::pow(10.f,-.05f*depth*(1-open));
        }
        for(int k=0;k<bins;++k)
        {
            const auto i=size_t(k);
            const float adjacent=(immediate[size_t(std::max(0,k-1))]+immediate[size_t(std::min(bins-1,k+1))])*.5f;
            const float target=.8f*immediate[i]+.2f*adjacent;
            auto& old=previousGain[i];old+=(target-old)*(target>old?gainOpen:gainClose);
            mask[i]=strength==0?1.f:old;
        }
        for(int ch=0;ch<channels;++ch)
        {
            for(int k=0;k<size;++k)fft[ch][size_t(k)]*=mask[size_t(std::min(k,size-k))];
            transform(fft[ch],true);
            const float scale=1.f/(2*size);
            for(int i=0;i<size;++i)ola[ch][size_t((sample+i)&ringMask)]+=fft[ch][size_t(i)].real()*window[size_t(i)]*scale;
        }
        if((++frame%4)==0)
        {
            for(int j=0;j<displayBands;++j)
            {
                const size_t k=size_t(visualBins[size_t(j)]);
                const auto scale=[this](float p){return std::clamp((10.f*std::log10(p*4.f/(size*size)+1.e-14f)+95)/95,0.f,1.f);};
                display.input[size_t(j)]=scale(shortPower[k]);
                display.noise[size_t(j)]=scale(floor[k]);
                display.atten[size_t(j)]=std::clamp(-20.f*std::log10(mask[k])*.028f,0.f,1.f);
            }
            frameDone=true;
        }
    }
};
}
