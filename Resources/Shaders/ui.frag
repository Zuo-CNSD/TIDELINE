in vec4 tint;
in vec2 uv;
uniform sampler2D atlas;
out vec4 result;
void main(){
    float ink=texture(atlas,uv,-.21).r;
    result=vec4(tint.rgb,tint.a*ink);
}
