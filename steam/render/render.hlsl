Texture2D image : register(t0);
SamplerState filtering : register(s0);
cbuffer View : register(b0){float2 origin;float2 extent;float4 parameters;};
struct Out {float4 p:SV_POSITION;float2 uv:TEXCOORD;float4 tint:COLOR;};
Out world(float4 projected:POSITION, float4 tint:COLOR,float2 uv:TEXCOORD){
    Out o;
    float w=rcp(max(projected.w,1e-8));
    float2 ndc=((projected.xy+0.5-origin)/extent-0.5)*float2(2,-2);
    o.p=float4(ndc,projected.z,1)*w;
    o.uv=uv;o.tint=tint.bgra;
    return o;
}
Out overlay(uint id:SV_VertexID){
    Out o;
    o.uv=float2((id<<1)&2,id&2);
    o.p=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);o.tint=1;
    return o;
}
// Unkeyed MAP texels always have unit alpha, including their mip levels.
float4 opaqueSurface(Out input):SV_TARGET{
    return image.Sample(filtering,input.uv)*input.tint;
}
float4 surface(Out input):SV_TARGET{
    float4 c=image.Sample(filtering,input.uv);
    // Premultiplied filtering keeps the key color out of visible edges.
    clip(c.a-0.125);
    return float4(c.rgb/max(c.a,0.001),c.a)*input.tint;
}
float4 linearSample(Out input){
    uint w,h;
    image.GetDimensions(w,h);
    float2 pixel=clamp(origin+input.uv*extent,origin+0.5,origin+extent-0.5);
    return image.Sample(filtering,pixel/float2(w,h));}

// FMV only. Coordinates are relative to the first texel center of the DVD aperture.
float4 cubicWeights(float t)
{
    float t2=t*t, t3=t2*t;
    return float4(-0.5*t+t2-0.5*t3, 1-2.5*t2+1.5*t3,
                  0.5*t+2*t2-1.5*t3, -0.5*t2+0.5*t3);
}
float4 cubicSample(Out input)
{
    float2 p=input.uv*extent-0.5;
    int2 base=int2(floor(p))+int2(origin);
    float4 wx=cubicWeights(frac(p.x)), wy=cubicWeights(frac(p.y));
    float3 sum=0, lo=1, hi=0;
    [unroll] for(int y=0;y<4;++y){
        float3 row=0;
        [unroll] for(int x=0;x<4;++x){
            int2 pos=clamp(base+int2(x-1,y-1),int2(origin),int2(origin+extent)-1);
            float3 c=image.Load(int3(pos,0)).rgb;
            row+=wx[x]*c;
            if(x>=1 && x<=2 && y>=1 && y<=2){
                lo=min(lo,c);
                hi=max(hi,c);
            }
        }
        sum+=wy[y]*row;
    }
    // Suppress bright and dark halos at high contrast transitions.
    return float4(clamp(sum,lo,hi),1);
}
// Use only for a decoder that delivers studio-range RGB to the canvas.
float4 expandLevels(float4 c)
{
    return float4(saturate((c.rgb*255.0-16.0)/219.0),c.a);
}
float4 filmRange(Out input):SV_TARGET {return expandLevels(cubicSample(input));}
float4 linearRange(Out input):SV_TARGET {return expandLevels(linearSample(input));}
float4 film(Out input):SV_TARGET {return cubicSample(input);}
float4 layer(Out input):SV_TARGET {
    input.uv=(input.p.xy-parameters.xy)*parameters.zw;
    return linearSample(input);
}
// One dash per logical two-pixel period.
float4 dots(Out input):SV_TARGET {
    float2 p = floor(input.uv * extent);
    float along = parameters.x > 0 ? p.x : p.y;
    clip(fmod(along, 2) - 0.5);
    return 1;
}
// Signed distance near the perimeter in output pixels. One pixel of
// coverage smoothing works independently of world MSAA and UI scaling.
float4 ellipse(Out input):SV_TARGET {
    float2 n = (input.p.xy - origin) / extent;
    float slope = max(2 * length(n / extent), 1e-6);
    float coverage = saturate(0.5 + (1 - dot(n,n)) / slope);
    return float4(parameters.rgb, 1) * (parameters.a * coverage);
}
// Apply the transfer function once, after all premultiplied layers have blended.
float4 displayGamma(Out input):SV_TARGET {
    float4 c=image.Load(int3(int2(input.p.xy),0));
    return float4(pow(saturate(c.rgb),parameters.x),c.a);
}
