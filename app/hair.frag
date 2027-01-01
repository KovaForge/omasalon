// Hair is lit along the strand: a bright band where the strand turns the light to the eye, darker at the root
// and at the edges. No see-through blending: a soft tip is cut out.
VARYING vec3 along;
VARYING vec3 seen;
VARYING vec2 place;
VARYING vec4 tint;

void MAIN()
{
    float grain = fract(sin(dot(floor(FRAGCOORD.xy), vec2(12.9898, 78.233))) * 43758.5453);
    if (place.y > 0.93 && grain < (place.y - 0.93) / 0.07)
        discard;
    vec3 t = normalize(along);
    vec3 l = normalize(vec3(0.35, 0.65, 0.65));
    float tl = dot(t, l);
    float diffuse = sqrt(max(1.0 - tl * tl, 0.0));
    vec3 h = normalize(l + normalize(seen));
    float th = dot(t, h);
    float shine = pow(max(1.0 - th * th, 0.0), 60.0) * 0.16;
    float root = mix(0.72, 1.0, smoothstep(0.0, 0.35, place.y));
    float edge = 1.0 - 0.18 * place.x * place.x;
    FRAGCOLOR = vec4(tint.rgb * (0.45 + 0.65 * diffuse) * root * edge + vec3(shine), 1.0);
}
