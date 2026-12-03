// Original filled escape-time fractal, intended for a custom GLES2 program.
#ifdef GL_ES
precision highp float;
#endif
varying vec2 v_uv;
uniform vec2 u_resolution;
uniform vec2 u_center;
uniform float u_span;
uniform vec2 u_julia;
uniform vec3 u_audio;
uniform float u_palette;
uniform int u_mode; // 0: Mandelbrot, 1: Julia

vec3 palette(float value)
{
    float t=fract(value)*6.0;
    vec3 a,b;
    if(t<1.0){a=vec3(.025,.02,.13);b=vec3(.04,.15,.48);}
    else if(t<2.0){a=vec3(.04,.15,.48);b=vec3(.17,.7,.91);t-=1.0;}
    else if(t<3.0){a=vec3(.17,.7,.91);b=vec3(.94,.98,.82);t-=2.0;}
    else if(t<4.0){a=vec3(.94,.98,.82);b=vec3(1.0,.65,.055);t-=3.0;}
    else if(t<5.0){a=vec3(1.0,.65,.055);b=vec3(.55,.11,.02);t-=4.0;}
    else{a=vec3(.55,.11,.02);b=vec3(.025,.02,.13);t-=5.0;}
    return mix(a,b,t*t*(3.0-2.0*t));
}
void main()
{
    vec2 p=v_uv-0.5;
    p.x*=u_resolution.x/u_resolution.y;
    p=u_center+p*u_span;
    vec2 z=u_mode==0?vec2(0.0):p;
    vec2 c=u_mode==0?p:u_julia+vec2(u_audio.y*.025,-u_audio.z*.018);
    float count=0.0,trap=100.0;
    bool escaped=false;
    for(int i=0;i<384;++i)
    {
        z=vec2(z.x*z.x-z.y*z.y,2.0*z.x*z.y)+c;
        trap=min(trap,abs(z.y)+abs(z.x)*.12);
        count=float(i);
        if(dot(z,z)>256.0){escaped=true;break;}
    }
    if(!escaped)
    {
        // Interior remains deep and solid; external colour bands carry detail.
        gl_FragColor=vec4(vec3(.003,.005,.012)*(1.0+u_audio.x),1.0);
        return;
    }
    float smoothCount=count+1.0-log2(max(.001,log2(max(1.001,length(z)))));
    float bands=smoothCount*.027+u_palette+u_audio.y*.08;
    vec3 colour=palette(bands);
    float stripe=.85+.15*cos(log(max(trap,.00001))*3.0+u_audio.z*2.5);
    colour*=stripe*(.82+u_audio.x*.5);
    gl_FragColor=vec4(clamp(colour,0.0,1.0),1.0);
}
