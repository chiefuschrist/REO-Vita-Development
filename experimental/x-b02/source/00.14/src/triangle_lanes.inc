// Evaluate the same pixel centers, winding and tolerance as the serial path.
// Four independent weights fit one ARM NEON vector. Empty groups never enter
// the texture/depth loop. Covered lanes still commit in ascending guest X.
using FourFloat=float __attribute__((vector_size(16)));
const int step=fast?4:1;
for(int block=minX;block<=maxX;block+=step){
    FourFloat weights0{},weights1{},weights2{};
    if(fast){
        const FourFloat dx=FourFloat{.5f,1.5f,2.5f,3.5f}+float(block)-fx2;
        weights0=(((fy1-fy2)*dx+(fx2-fx1)*(py-fy2))*winding)*invAbsDenom;
        weights1=(((fy2-fy0)*dx+(fx0-fx2)*(py-fy2))*winding)*invAbsDenom;
        weights2=1.f-weights0-weights1;
        const auto pass=(weights0>=-kEdgeEpsilon)&(weights1>=-kEdgeEpsilon)&(weights2>=-kEdgeEpsilon);
        if(!(pass[0]|pass[1]|pass[2]|pass[3]))continue;
    }
    for(int lane=0;lane<step && block+lane<=maxX;++lane){
        int x=block+lane;
        float w0,w1,w2;
        if(fast){w0=weights0[lane];w1=weights1[lane];w2=weights2[lane];}
        else{
            const float px=float(x)+.5f;
            w0=(((fy1-fy2)*(px-fx2)+(fx2-fx1)*(py-fy2))*winding)*invAbsDenom;
            w1=(((fy2-fy0)*(px-fx2)+(fx0-fx2)*(py-fy2))*winding)*invAbsDenom;
            w2=1.f-w0-w1;
        }
