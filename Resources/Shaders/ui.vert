layout(location=0)in vec2 position;
layout(location=1)in vec2 uvIn;
layout(location=2)in vec4 color;
uniform vec2 view;
out vec2 uv;
out vec4 tint;
void main(){
    gl_Position=vec4(position/view*vec2(2.,-2.)+vec2(-1.,1.),0.,1.);
    uv=uvIn;tint=color;
}
