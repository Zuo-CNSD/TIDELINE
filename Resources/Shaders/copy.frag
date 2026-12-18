uniform sampler2D src;
in vec2 uv;
out vec4 color;
void main(){color=texture(src,vec2(uv.x,1.-uv.y));}
