// Hair is lit along the strand: a bright band where the strand turns the light to the eye, darker at the root
// and at the edges. The band has the hair's own colour, so that dark hair does not turn grey.
VARYING vec3 along;
VARYING vec3 seen;
VARYING vec2 place;
VARYING vec4 tint;

void MAIN()
{
    vec3 t = normalize(along);
    vec3 l = normalize(vec3(0.35, 0.65, 0.65));
    float tl = dot(t, l);
    float diffuse = sqrt(max(1.0 - tl * tl, 0.0));
    vec3 h = normalize(l + normalize(seen));
    float th = dot(t, h);
    float shine = pow(max(1.0 - th * th, 0.0), 140.0);
    // The band is narrow and soft, and of the hair's own colour: with white in it, dyed hair looks like metal.
    vec3 gloss = shine * (tint.rgb * 0.22 + vec3(0.012));
    float root = mix(0.72, 1.0, smoothstep(0.0, 0.35, place.y));
    float edge = 1.0 - 0.18 * place.x * place.x;
    FRAGCOLOR = vec4(tint.rgb * (0.5 + 0.5 * diffuse) * root * edge + gloss, 1.0);
}
