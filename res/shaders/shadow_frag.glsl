#version 330

in vec2 fragTexCoord;

uniform sampler2D texture0;

void main()
{
    if (texture(texture0, fragTexCoord).a < 0.5) {
        discard;
    }
}
