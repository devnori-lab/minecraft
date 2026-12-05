#version 330 core
in vec2 vUV;
in vec4 vColor;
out vec4 FragColor;

uniform sampler2D uTexture;

void main(){
    // UV < 0 means "solid colour quad"; otherwise sample the atlas and tint it
    vec4 tex = (vUV.x < 0.0) ? vec4(1.0) : texture(uTexture, vUV);
    FragColor = tex * vColor;
}