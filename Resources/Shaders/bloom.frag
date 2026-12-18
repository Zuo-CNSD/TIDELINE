uniform sampler2D src;
uniform vec2 axis;
uniform int filterPass;
in vec2 uv;
out vec4 color;
void main(){
    vec2 off=axis;
    if(filterPass==0){
        vec3 value=(texture(src,uv+off).rgb+texture(src,uv-off).rgb+
                    texture(src,uv+vec2(off.x,-off.y)).rgb+texture(src,uv+vec2(-off.x,off.y)).rgb)*.25;
        color=vec4(min(vec3(10.),value)*smoothstep(.95,2.48,max(max(value.r,value.g),value.b)),1.);
    }else{
        vec3 value=texture(src,uv).rgb*.227027;
        value+=(texture(src,uv+off*1.384615).rgb+texture(src,uv-off*1.384615).rgb)*.316216;
        value+=(texture(src,uv+off*3.230769).rgb+texture(src,uv-off*3.230769).rgb)*.070270;
        color=vec4(value,1.);
    }
}
