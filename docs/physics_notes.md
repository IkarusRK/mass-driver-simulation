# Notas de Física e Modelagem

Este documento descreve os modelos físicos simplificados aplicados na simulação do **Mass Driver** (`mass-driver-simulation`). A simulação aborda dois ambientes de voo distintos: a aceleração em guia eletromagnética (trilho fechado) e o voo livre suborbital/orbital.

## 1. Dinâmica da Atmosfera e Arrasto Aerodinâmico

O modelo de arrasto atmosférico estima a força que atua contra o movimento do payload durante sua passagem pelas camadas mais densas da atmosfera. A força de arrasto ($F_d$) é estimada pela fórmula clássica da aerodinâmica:

$$F_d = \frac{1}{2} \rho(h) \cdot v^2 \cdot C_d \cdot A$$

Onde:
*   $\rho(h)$ é a densidade atmosférica local ($kg/m^3$) como função da altitude $h$, interpolada a partir do arquivo [atmosphere_density.csv](file:///c:/Users/Ikaru/Documents/GitHub/mass-driver-simulation/data/atmosphere_density.csv).
*   $v$ é a velocidade do payload ($m/s$).
*   $C_d$ é o coeficiente de arrasto do payload (adimensional), definido no arquivo [payload_specs.json](file:///c:/Users/Ikaru/Documents/GitHub/mass-driver-simulation/config/payload_specs.json).
*   $A$ é a área frontal exposta do payload ($m^2$).

### Estabilização por Rotação (Spin Stabilization)
Para mitigar instabilidades provocadas pelo vento transversal (wind shear) e pela assimetria do empuxo, o payload é acelerado com uma rotação axial em torno do seu eixo de simetria. O arrasto de rotação gera um momento de atrito adicional que reduz marginalmente a energia axial:

$$\tau_{\text{spin}} = -\frac{1}{2} C_f \cdot \rho(h) \cdot \omega^2 \cdot R^5$$

## 2. Modelo de Gravidade Terrestre

Para a modelagem da atração gravitacional, utilizamos um modelo unidimensional radial simplificado derivado da Lei da Gravitação Universal de Newton, ajustado para a variação da aceleração local ($g$):

$$g(h) = g_0 \left( \frac{R_e}{R_e + h} \right)^2$$

Onde:
*   $g_0$ é a aceleração gravitacional ao nível do mar ($9.7803 \, m/s^2$ no local equatorial [launch_site.json](file:///c:/Users/Ikaru/Documents/GitHub/mass-driver-simulation/config/launch_site.json)).
*   $R_e$ é o raio médio da Terra ($6371000 \, m$).
*   $h$ é a altitude em relação ao nível do mar ($m$).

Os valores discretos para validação e comparação rápida são tabelados em [earth_gravity_model.csv](file:///c:/Users/Ikaru/Documents/GitHub/mass-driver-simulation/data/earth_gravity_model.csv).

## 3. Solver Numérico (RK4)

A propagação da trajetória espacial de voo livre usa o método numérico Runge-Kutta de 4ª Ordem (RK4) com passo adaptativo. Dado um estado de variáveis diferenciais $\vec{y} = [\vec{x}, \vec{v}]^T$, o próximo passo de integração é estimado através de:

$$\vec{y}_{n+1} = \vec{y}_n + \frac{dt}{6} (k_1 + 2k_2 + 2k_3 + k_4)$$

Onde os coeficientes avaliam a função de dinâmica $\vec{f}(t, \vec{y})$:
*   $k_1 = \vec{f}(t_n, \vec{y}_n)$
*   $k_2 = \vec{f}(t_n + \frac{dt}{2}, \vec{y}_n + \frac{dt}{2} k_1)$
*   $k_3 = \vec{f}(t_n + \frac{dt}{2}, \vec{y}_n + \frac{dt}{2} k_2)$
*   $k_4 = \vec{f}(t_n + dt, \vec{y}_n + dt k_3)$

O desvio acumulado do solver ("solver drift") é medido comparando a conservação de energia total do sistema em ambiente sem arrasto aerodinâmico ($h > 140 \, km$). Se o desvio exceder o limite de tolerância configurado em [simulation_profile.json](file:///c:/Users/Ikaru/Documents/GitHub/mass-driver-simulation/config/simulation_profile.json), o passo de integração ($dt$) é dinamicamente reduzido.
