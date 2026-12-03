// Fluid-nebula concept shader. PC preview only; not integrated into PS4 yet.
#ifdef GL_ES
precision highp float;
#endif
varying vec2 v_uv;
uniform vec2 u_resolution;
uniform float u_time;
uniform vec3 u_audio;

float hash(vec3 p)
{
    p=fract(p*.1031);p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
float noise(vec3 p)
{
    vec3 i=floor(p),f=fract(p);f=f*f*(3.0-2.0*f);
    return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),f.x),
        mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),f.x),f.y),
        mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),f.x),
        mix(hash(i+vec3(0,1,1)),hash(i+vec3(1,1,1)),f.x),f.y),f.z);
}
float fbm(vec3 p)
{
    float value=0.0,weight=.55;
    for(int i=0;i<4;++i)
    {
        value+=noise(p)*weight;
        p=p*2.03+vec3(7.1,3.7,5.3);weight*=.48;
    }
    return value;
}
vec2 curl(vec2 p,vec2 centre,float spin)
{
    vec2 d=p-centre;
    float angle=spin*exp(-dot(d,d)*.55);
    float sn=sin(angle),cs=cos(angle);
    return centre+vec2(cs*d.x-sn*d.y,sn*d.x+cs*d.y);
}
void main()
{
    vec2 screen=(v_uv-.5)*vec2(u_resolution.x/u_resolution.y,1.0);
    vec2 p=screen*3.2;
    float t=u_time;
    // Uneven local stirring, rather than spinning or scaling the whole image.
    p=curl(p,vec2(-.85,.2),1.5+.7*sin(t*.23)+u_audio.x*.35);
    p=curl(p,vec2(.9,-.25),-1.8-.7*sin(t*.19+1.0)-u_audio.x*.22);
    vec3 base=vec3(p,t*.16);
    vec3 warp=vec3(fbm(base*.63+vec3(0,0,t*.09)),
        fbm(base*.63+vec3(5.2,1.3,-t*.07)),fbm(base*.63+vec3(2.7,7.1,t*.05)))-.5;
    vec3 colour=vec3(0.0);float transmission=1.0;
    for(int i=0;i<12;++i)
    {
        float z=-1.1+float(i)*.2;
        vec3 q=vec3(p*(1.0+z*.045),z+t*.1)+warp*1.9;
        q.xy+=vec2(sin(z*2.0+t*.2),cos(z*1.7-t*.15))*.16;
        float f=fbm(q*1.65+vec3(t*.05,-t*.08,0));
        float density=smoothstep(.34,.73,f)*1.8;
        float next=fbm((q+vec3(-.12,.16,-.14))*1.65+vec3(t*.05,-t*.08,0));
        float lighting=clamp(.55+(next-f)*5.0,.12,1.0);
        float shade=mix(.15,1.0,lighting);
        float tint=.5+.5*sin(p.x*.7-p.y*.45+z*1.5+warp.z*3.0);
        vec3 violet=vec3(.32,.025,.63),cyan=vec3(.015,.58,.78);
        vec3 gas=mix(violet,cyan,tint);
        float warm=smoothstep(.52,.8,fbm(q*.65+vec3(9,3,t*.07)));
        gas=mix(gas,vec3(.95,.12,.28),warm*.65);
        float filament=exp(-abs(f-.55)*42.0)*lighting;
        vec3 emission=gas*shade*(.8+u_audio.x*.3)
            +mix(vec3(.12,.8,1),vec3(.8,.28,.85),1.0-tint)*filament*(.18+u_audio.z*.2);
        float alpha=1.0-exp(-density*.35);
        colour+=transmission*emission*alpha;
        transmission*=1.0-alpha;
    }
    colour=vec3(1.0)-exp(-colour*2.6);
    float vignette=1.0-.32*smoothstep(.2,1.1,length(screen));
    colour=pow(max(colour,vec3(0.0)),vec3(.9))*vignette;
    gl_FragColor=vec4(colour,1.0);
}
