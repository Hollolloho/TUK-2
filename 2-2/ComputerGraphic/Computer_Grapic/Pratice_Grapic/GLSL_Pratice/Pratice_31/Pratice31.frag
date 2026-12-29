#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D imageTexture;
uniform float alpha;

void main()
{
	// 래스터라이저가 면 안에서 보간한 UV 위치의 이미지 색을 읽는다.
	fragColor = vec4(texture(imageTexture, uv).rgb, alpha);
}
