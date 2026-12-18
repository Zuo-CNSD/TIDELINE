layout(location=0)in vec3 vertex;
layout(location=1)in vec3 n;
layout(location=2)in vec4 rgba;
layout(location=4)in vec4 material;
uniform mat4 mvp;
out vec3 tint;
void main(){
    tint=rgba.rgb*(.36+.64*max(0.,dot(n,normalize(vec3(1.,1.,1.)))));
    if(material.z==1.)tint=vec3(.28,.82,.97);
    gl_Position=mvp*vec4(vertex,1.);
}
