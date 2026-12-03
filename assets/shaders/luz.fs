#version 330
in vec3 posicion;
in vec3 normal;
in vec2 uv;
in vec4 colorVertice;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 ojo;
uniform vec3 foco;
uniform vec3 objetivo;
// X: ambiente. Y: componente difusa. Z: especular. W: exponente de brillo.
uniform vec4 acabado;
out vec4 finalColor;

void main()
{
    vec3 n = normalize(normal);
    vec3 v = normalize(ojo - posicion);
    vec3 global = normalize(vec3(0.35, 1.0, 0.48));
    vec3 alFoco = foco - posicion;
    float distancia = length(alFoco);
    vec3 l = alFoco / max(distancia, 0.001);
    float cono = smoothstep(0.68, 0.90, dot(-l, normalize(objetivo - foco)));
    float intensidad = 2.7 * cono / (1.0 + 0.16 * distancia * distancia);

    float difusa = max(dot(n, global), 0.0);
    float puntual = max(dot(n, l), 0.0);
    float brilloGlobal = pow(max(dot(n, normalize(global + v)), 0.0), acabado.w);
    float brilloFoco = pow(max(dot(n, normalize(l + v)), 0.0), acabado.w);

    vec3 frio = vec3(0.67, 0.78, 1.0);
    vec3 calido = vec3(1.0, 0.73, 0.47);
    vec4 base = texture(texture0, uv) * colDiffuse * colorVertice;
    vec3 irradiancia = vec3(acabado.x) +
        acabado.y * (difusa * frio + intensidad * puntual * calido);
    vec3 reflejo = acabado.z * (
        brilloGlobal * step(0.001, difusa) * 0.16 * frio +
        brilloFoco * step(0.001, puntual) * intensidad * calido);
    finalColor = vec4(base.rgb * irradiancia + reflejo, base.a);
}
