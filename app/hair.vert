// The core gives the middle of each strand. Here each row is pushed to both sides, across the view.
VARYING vec3 along;
VARYING vec3 seen;
VARYING vec2 place;
VARYING vec4 tint;

void MAIN()
{
    vec3 world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
    along = normalize(mat3(MODEL_MATRIX) * NORMAL);
    seen = normalize(CAMERA_POSITION - world);
    vec3 side = cross(along, seen);
    side /= max(length(side), 0.001);
    place = vec2(sign(UV0.x), UV0.y);
    tint = COLOR;
    world += side * UV0.x;
    POSITION = VIEWPROJECTION_MATRIX * vec4(world, 1.0);
}
