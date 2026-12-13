#version 460 core
out vec4 FragColor;

#define MAX_POINT_LIGHTS 16
#define MAX_SPOT_LIGHTS 16  

#define BLINNPHONG 0
#define PBR 1

const float PI = 3.14159265359;

layout (std140, binding = 0) uniform LightSpaceMatrices
{
    mat4 lightSpaceMatrices[16];
};

struct Material{
    sampler2D texture_diffuse;
    sampler2D texture_specular;
    float shininess;
};

struct PBRMaterial{
    sampler2D albedoMap;
    sampler2D metallicMap;
    sampler2D roughnessMap;
    sampler2D aoMap;

    float metallicFactor;
    float roughnessFactor;
};

struct Surface{
    vec3 pos, N, Ng;
    vec3 albedo;

    //BLINN-PHONG
    float specMask, shininess;

    //PBR
    float metallic, roughness, ao;
};

struct dirLight{
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    vec3 direction;
};

struct pointLight{
    vec3 position;

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct spotLight{
    vec3 position;
    vec3 direction;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;

    float cutoff;
    float outercutoff;

    float constant;
    float linear;
    float quadratic;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec4 fragPosLightSpace;
in mat3 TBN;

uniform vec3 viewPos;

uniform dirLight dirlight;
uniform pointLight pLights[MAX_POINT_LIGHTS];
uniform int pl_num;
uniform spotLight spotlight[MAX_SPOT_LIGHTS];
uniform int sl_num;

uniform bool blinn;
uniform Material material;
uniform PBRMaterial pbrMat;

uniform sampler2D dirShadowMap;

#define MAX_SPOT_SHADOWS 4
uniform sampler2D spotShadowMap[MAX_SPOT_SHADOWS];
uniform mat4 spotLightSpace[MAX_SPOT_SHADOWS];

#define MAX_POINT_SHADOWS 2
uniform samplerCube pointShadowMap[MAX_POINT_SHADOWS];
uniform int pointShadowCount;
uniform float pointFarPlane;

uniform sampler2D normalMap;
uniform bool useNormalMap;

uniform float height_scale;
uniform sampler2D parallaxDepthMap;
uniform bool useParallaxMap;
uniform bool parallaxClip;

uniform int shadingModel;

uniform bool packedMR;
uniform vec3 baseColor;

float calcDirShadow(Surface s, dirLight light);
float sampleDirShadowCascade(Surface s, int layer, vec3 lightDirection, out bool valid);
float getPoissonRotationAngle(vec2 pixelCoord);
float calcSpotShadow(int i, vec3 fragPos, vec3 normal,vec3 lightDir);
float CalcPointShadow(int i, vec3 fragPos, vec3 lightPos, vec3 normal);
vec2 ParallaxMapping(vec2 uv, vec3 v);

//CSM DEBUG FUNCTIONS
uniform bool dirShadowCascadeDebug;
vec3 cascadeDebugColorForLayer(int layer);
vec3 getCascadeDebugColor(float depthValue);

uniform int dirShadowCascadeCount;
uniform float farPlane;
uniform int dirShadowPcfRadius;
uniform int dirShadowPcfMode;
uniform int dirShadowAdaptivePcf;
uniform float cascadePlaneDistances[3];
uniform float cascadeBlendHalfWidths[3];
uniform sampler2DArrayShadow dirShadowMapArray;
uniform mat4 camViewMatrix;

const int DIR_POISSON_SAMPLE_COUNT = 16;

const vec2 DIR_POISSON_DISK[16] = vec2[16](
    vec2(-0.9420, -0.3991),
    vec2( 0.9456, -0.7689),
    vec2(-0.0942, -0.9294),
    vec2( 0.3450,  0.2939),

    vec2(-0.9159,  0.4577),
    vec2(-0.8154, -0.8791),
    vec2(-0.3828,  0.2768),
    vec2( 0.9748,  0.7565),

    vec2( 0.4432, -0.9751),
    vec2( 0.5374, -0.4737),
    vec2(-0.2650, -0.4189),
    vec2( 0.7920,  0.1909),

    vec2(-0.2419,  0.9971),
    vec2(-0.8141,  0.9144),
    vec2( 0.1998,  0.7864),
    vec2( 0.1438, -0.1410)
);

//PBR FUNCTIONS
vec3 brdfPBR(Surface s, vec3 L, vec3 V, vec3 radiance);
vec3 brdfBlinnPhong(Surface s, vec3 L, vec3 V, vec3 radiance);
vec3 shade(Surface s, vec3 V);
vec3 evalBRDF(Surface s, vec3 L, vec3 V, vec3 radiance);

void main() {
    vec2 uv = TexCoords;

    if (useParallaxMap) {
        uv = ParallaxMapping(uv, normalize(transpose(TBN) * (viewPos - FragPos)));
        if (parallaxClip && (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0)) discard;
    }

    vec3 norm = normalize(Normal);

    if (useNormalMap)
        norm = normalize(TBN * (texture(normalMap, uv).rgb * 2.0 - 1.0));

    vec3 viewDir = normalize(viewPos - FragPos);

    Surface s;
    s.pos = FragPos;
    s.N = norm;
    s.Ng = normalize(Normal);
    s.ao = 1.0;

    s.albedo = texture(material.texture_diffuse, uv).rgb;

    if (shadingModel == BLINNPHONG) {
        s.specMask = texture(material.texture_specular, uv).r;
        s.shininess = material.shininess;
    }
    else if (shadingModel == PBR) {
        if (packedMR) {
            vec3 mr = texture(pbrMat.roughnessMap, uv).rgb;
            s.metallic  = mr.b * pbrMat.metallicFactor;
            s.roughness = clamp(mr.g * pbrMat.roughnessFactor, 0.04, 1.0);
        } else{
            s.metallic = texture(pbrMat.metallicMap, uv).r * pbrMat.metallicFactor;
            s.roughness = clamp(texture(pbrMat.roughnessMap, uv).r * pbrMat.roughnessFactor, 0.04, 1.0);
        }
        s.ao = texture(pbrMat.aoMap, uv).r;
    }

    FragColor = vec4(shade(s, viewDir), 1.0);
    
    /*if (dirShadowCascadeDebug)
    {
        vec3 shadedColor = shade(s, viewDir);
        vec4 fragView = camViewMatrix * vec4(s.pos, 1.0);
        float viewDepth = abs(fragView.z);

        vec3 cascadeColor = getCascadeDebugColor(viewDepth);

        shadedColor = mix(
            shadedColor,
            cascadeColor,
            0.30
        );

        FragColor = vec4(shadedColor, 1.0);
    }*/
}

vec3 brdfPBR(Surface s, vec3 L, vec3 V, vec3 radiance) {
    vec3 H = normalize(V + L);

    float NDotL = max(dot(s.N, L), 0.0);
    float NDotV = max(dot(s.N, V), 1e-4);
    float NdotH = max(dot(s.N, H), 0.0);

    float a = s.roughness * s.roughness;
    float a2 = a * a;
    float dd = NdotH * NdotH * (a2 - 1.0) + 1.0;
    float D = a2 / (PI * dd * dd);

    float k = (s.roughness + 1.0) * (s.roughness + 1.0) / 8.0;
    float G = (NDotV / (NDotV * (1.0 - k) + k)) * 
              (NDotL / (NDotL * (1.0 - k) + k));
    
    vec3 F0 = mix(vec3(0.04), s.albedo, s.metallic);
    vec3 F = F0 + (1.0 - F0) * pow(clamp(1.0 - max(dot(H, V), 0.0), 0.0, 1.0), 5.0);

    vec3 spec = (D * G * F) / (4.0 * NDotV * NDotL + 1e-4);
    vec3 kD = (1.0 - F) * (1.0 - s.metallic);

    return (kD * s.albedo / PI + spec) * radiance * NDotL;
}

vec3 brdfBlinnPhong(Surface s, vec3 L, vec3 V, vec3 radiance) {
    float diff = max(dot(s.N, L), 0.0);
    float spec = blinn ? pow(max(dot(s.N, normalize(L + V)), 0.0), s.shininess)
                       : pow(max(dot(V, reflect(-L, s.N)), 0.0), s.shininess);

    return (s.albedo * diff + vec3(s.specMask * spec)) * radiance;
}

vec3 evalBRDF(Surface s, vec3 L, vec3 V, vec3 radiance) {
    return (shadingModel == BLINNPHONG) ? brdfBlinnPhong(s, L, V, radiance)
                                        : brdfPBR(s, L, V, radiance);
}

vec3 shade(Surface s, vec3 V) {
    vec3 Lo = vec3(0.0), ambient = vec3(0.0);

    vec3 Ld = normalize(-dirlight.direction);
    Lo += evalBRDF(s, Ld, V, dirlight.diffuse * (1.0 - calcDirShadow(s, dirlight)));
    ambient += dirlight.ambient * s.albedo;

    for (int i = 0; i < pl_num; i++) {
        pointLight l = pLights[i];
        vec3 L = normalize(l.position - s.pos);
        float d = length(l.position - s.pos);
        float att = 1.0 / (l.constant + l.linear * d + l.quadratic * d * d);
        float sh = (i < pointShadowCount) ? CalcPointShadow(i, s.pos, l.position, s.Ng) : 0.0;
        Lo += evalBRDF(s, L, V, l.diffuse * att * (1.0 - sh));
        ambient += l.ambient * att;
    }

    for (int i = 0; i < sl_num; i++) {
        spotLight l = spotlight[i];
        vec3 L = normalize(l.position - s.pos);
        float d = length(l.position - s.pos);
        float att = 1.0 / (l.constant + l.linear * d + l.quadratic * d * d);
        float theta = dot(-L, normalize(l.direction));
        float cone = clamp((theta - l.outercutoff) / (l.cutoff - l.outercutoff), 0.0, 1.0);
        float sh = calcSpotShadow(i, s.pos, s.Ng, L);
        Lo += evalBRDF(s, L, V, l.diffuse * att * cone * (1.0 - sh));
        ambient += l.ambient * att * cone;
    }

    return ambient * s.albedo * s.ao + Lo;
}

float getPoissonRotationAngle(vec2 pixelCoord)
{
    vec2 pixel = floor(pixelCoord);

    float randomValue = fract(
        sin(dot(pixel, vec2(12.9898, 78.233)))
        * 43758.5453
    );

    return randomValue * (2.0 * PI);
}

float sampleDirShadowCascade(Surface s, int layer, vec3 lightDirection, out bool valid) {
    valid = false;

    // Transform fragment into the selected cascade.
    vec4 lightSpacePos = lightSpaceMatrices[layer] * vec4(s.pos, 1.0);

    if (abs(lightSpacePos.w) < 0.000001)
        return 0.0;

    vec3 projCoords = lightSpacePos.xyz / lightSpacePos.w;
    projCoords = projCoords * 0.5 + 0.5;

    if (
        any(lessThan(projCoords, vec3(0.0))) ||
        any(greaterThan(projCoords, vec3(1.0)))
    )
        return 0.0;

    valid = true;

    float currentDepth = projCoords.z;

    vec3 normal = normalize(s.Ng);
    vec3 lightDir = normalize(-lightDirection);

    float bias = max(
        0.05 * (1.0 - dot(normal, lightDir)),
        0.005
    );

    //float bias = 0.0;

    const float biasModifier = 0.5;

    if (layer == dirShadowCascadeCount - 1) {
        bias *= 1.0 / (farPlane * biasModifier);
    }
    else {
        bias *= 1.0 / (cascadePlaneDistances[layer] * biasModifier);
    }

    // Configurable PCF filtering.
    int radius = clamp(dirShadowPcfRadius, 1, 3);

    float shadow = 0.0;
    float totalWeight = 0.0;

    // Gaussian distribution width.
    float sigma = max(float(radius) * 0.65, 0.75);

    vec2 texelSize = 1.0 / vec2(textureSize(dirShadowMapArray, 0).xy);

    if (dirShadowPcfMode == 1) {
        int poissonSampleCount = DIR_POISSON_SAMPLE_COUNT;

        if (dirShadowAdaptivePcf == 1)
        {
            if (layer == 2)
                poissonSampleCount = 12;
            else if (layer == 3)
                poissonSampleCount = 8;
        }

        // Generate deterministic rotation.
        float rotationAngle =
            getPoissonRotationAngle(gl_FragCoord.xy);

        float cosAngle = cos(rotationAngle);
        float sinAngle = sin(rotationAngle);

        // 2D rotation matrix.
        mat2 rotation = mat2(
            cosAngle,  sinAngle,
        -sinAngle,  cosAngle
        );

        for (int i = 0; i < poissonSampleCount; ++i)
        {
            // Rotate Poisson sample position.
            vec2 rotatedSample =
                rotation * DIR_POISSON_DISK[i];

            // Apply configurable sampling radius.
            vec2 poissonOffset =
                rotatedSample * float(radius);

            vec2 sampleUV =
                projCoords.xy + poissonOffset * texelSize;

            // Hardware-assisted depth comparison.
            float comparison = texture(
                dirShadowMapArray,
                vec4(
                    sampleUV,
                    float(layer),
                    currentDepth - bias
                )
            );

            float sampleShadow = 1.0 - comparison;

            // Gaussian weighting.
            float distanceSquared =
                dot(poissonOffset, poissonOffset);

            float weight = exp(
                -0.5 * distanceSquared / (sigma * sigma)
            );

            shadow += sampleShadow * weight;
            totalWeight += weight;
        }
    }
    else {
        for (int x = -3; x <= 3; ++x) {
            if (abs(x) > radius)
                continue;

            for (int y = -3; y <= 3; ++y) {
                if (abs(y) > radius)
                    continue;

                // Hardware-assisted depth comparison.
                float comparison = texture(
                    dirShadowMapArray,
                    vec4(
                        projCoords.xy + vec2(x, y) * texelSize,
                        float(layer),
                        currentDepth - bias
                    )
                );

                // Convert visibility into shadow contribution.
                // GL_LEQUAL returns 1.0 when the fragment is lit.
                float sampleShadow = 1.0 - comparison;

                // Preserve Gaussian weighting.
                float distanceSquared = float(x * x + y * y);

                float weight = exp(
                    -0.5 * distanceSquared / (sigma * sigma)
                );

                shadow += sampleShadow * weight;

                totalWeight += weight;
            }
        }
    }

    return shadow / max(totalWeight, 0.00001);
}

float calcDirShadow(Surface s, dirLight light)
{
    vec4 fragPosViewSpace =
        camViewMatrix * vec4(s.pos, 1.0);

    float depthValue = abs(fragPosViewSpace.z);

    // Outside directional shadow coverage.
    if (depthValue >= farPlane)
        return 0.0;

    // Check the three cascade boundaries.
    for (int i = 0; i < dirShadowCascadeCount - 1; ++i)
    {
        float split = cascadePlaneDistances[i];
        float halfWidth = cascadeBlendHalfWidths[i];

        float blendStart = split - halfWidth;
        float blendEnd = split + halfWidth;

        // Fragment is inside the blending region.
        if (
            halfWidth > 0.0 &&
            depthValue >= blendStart &&
            depthValue <= blendEnd
        )
        {
            bool validA;
            bool validB;

            float shadowA = sampleDirShadowCascade(s, i, light.direction, validA);
            float shadowB = sampleDirShadowCascade(s, i + 1, light.direction, validB);

            // Both cascades are valid.
            if (validA && validB)
            {
                float blendWeight = smoothstep(blendStart, blendEnd, depthValue);
                return mix(shadowA, shadowB, blendWeight);
            }

            // Fallback.
            if (validA)
                return shadowA;
            if (validB)
                return shadowB;

            return 0.0;
        }

        // Normal cascade selection.
        if (depthValue < split)
        {
            bool valid;
            float shadow = sampleDirShadowCascade(s, i, light.direction, valid);
            return valid ? shadow : 0.0;
        }
    }

    // Final cascade.
    bool valid;

    float shadow = sampleDirShadowCascade(
        s,
        dirShadowCascadeCount - 1,
        light.direction,
        valid
    );

    return valid ? shadow : 0.0;
}

float calcSpotShadow(int i, vec3 fragPos, vec3 normal,vec3 lightDir){
    vec4 lp = spotLightSpace[i] * vec4(fragPos, 1.0);
    vec3 proj = lp.xyz / lp.w;
    proj = proj * 0.5 + 0.5;

    if (proj.z > 1.0 || proj.x < 0.0 || proj.x > 1.0 || proj.y < 0.0 || proj.y > 1.0)
        return 0.0; // outside the shadow frustum: treat as lit

    float bias = max(0.005 * (1.0 - dot(normal, lightDir)), 0.0002);
    vec2 texel = 1.0 / textureSize(spotShadowMap[i], 0);
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y) {
            float d = texture(spotShadowMap[i], proj.xy + vec2(x, y) * texel).r;
            shadow += (proj.z - bias > d) ? 1.0 : 0.0;
        }

    return shadow / 9.0;
}

vec3 sampleOffsetDirections[20] = vec3[]
(
    vec3( 1, 1, 1), vec3( 1, -1, 1), vec3(-1, -1, 1), vec3(-1, 1, 1),
    vec3( 1, 1, -1), vec3( 1, -1, -1), vec3(-1, -1, -1), vec3(-1, 1, -1),
    vec3( 1, 1, 0), vec3( 1, -1, 0), vec3(-1, -1, 0), vec3(-1, 1, 0),
    vec3( 1, 0, 1), vec3(-1, 0, 1), vec3( 1, 0, -1), vec3(-1, 0, -1),
    vec3( 0, 1, 1), vec3( 0, -1, 1), vec3( 0, -1, -1), vec3( 0, 1, -1)
);

float CalcPointShadow(int i, vec3 fragPos, vec3 lightPos, vec3 normal) {
    vec3 fragToLight = fragPos - lightPos;
    float currentDepth = length(fragToLight);
    if (currentDepth > pointFarPlane) return 0.0;

    float shadow = 0.0;

    vec3 norm = normalize(normal);
    vec3 lightDir = normalize(lightPos - fragPos);//normalize(fragToLight);
    float bias = max(0.05 * (1.0 - dot(norm, lightDir)), 0.005);
    //float bias = 0.15;
    
    int samples = 20;
    float viewDistance = length(viewPos - fragPos);
    float diskRadius = (1.0 + (viewDistance / pointFarPlane)) / 25.0;

    for(int j = 0; j < samples; ++j)
    {
        float closestDepth = texture(pointShadowMap[i], fragToLight + sampleOffsetDirections[j] * diskRadius).r;
        closestDepth *= pointFarPlane;
        if (currentDepth - bias > closestDepth)
            shadow += 1.0;
    }

    shadow /= float(samples);

    return shadow;
}

vec2 ParallaxMapping(vec2 uv, vec3 v){
    float numLayers = mix(64.0, 8.0, abs(v.z));
    float layerDepth = 1.0 / numLayers;
    vec2 delta = (v.xy / max(v.z, 0.05) * height_scale) / numLayers;

    vec2 cur = uv;
    float curDepth = 0.0;
    float h = textureLod(parallaxDepthMap, cur, 0.0).r;

    //for (int i = 0; i < 64 && curDepth < h; i++) {
    for (int i = 0; i < int(numLayers); i++) {
        if (curDepth >= h)
        {
            break; 
        }

        cur -= delta;
        h = textureLod(parallaxDepthMap, cur, 0.0).r;
        curDepth += layerDepth;
    }

    vec2 prev = cur + delta;
    float after  = h - curDepth;
    float before = textureLod(parallaxDepthMap, prev, 0.0).r - curDepth + layerDepth;
    float w = after / (after - before);
    return prev * w + cur * (1.0 - w);
}

// Returns a distinct color for each cascade.
vec3 cascadeDebugColorForLayer(int layer)
{
    if (layer == 0)
        return vec3(0.10, 0.35, 1.00); // Blue

    if (layer == 1)
        return vec3(0.10, 0.85, 0.35); // Green

    if (layer == 2)
        return vec3(1.00, 0.72, 0.10); // Yellow

    return vec3(0.75, 0.25, 1.00);     // Purple
}

// Determines the selected cascade using camera-space depth.
vec3 getCascadeDebugColor(float depthValue)
{
    // Outside directional shadow coverage.
    if (depthValue >= farPlane)
        return vec3(0.12);

    for (int i = 0; i < dirShadowCascadeCount - 1; ++i)
    {
        float split = cascadePlaneDistances[i];
        float halfWidth = cascadeBlendHalfWidths[i];

        float blendStart = split - halfWidth;
        float blendEnd = split + halfWidth;

        // Visualize the overlapping cascade region.
        if (
            halfWidth > 0.0 &&
            depthValue >= blendStart &&
            depthValue <= blendEnd
        )
        {
            float blendWeight = smoothstep(
                blendStart,
                blendEnd,
                depthValue
            );

            return mix(
                cascadeDebugColorForLayer(i),
                cascadeDebugColorForLayer(i + 1),
                blendWeight
            );
        }

        if (depthValue < split)
            return cascadeDebugColorForLayer(i);
    }

    return cascadeDebugColorForLayer(
        dirShadowCascadeCount - 1
    );
}