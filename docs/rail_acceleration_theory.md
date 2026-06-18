# Teoria de Aceleração Eletromagnética no Trilho

Este documento resume a fundamentação física por trás do modelo de propulsão eletromagnética simulado no módulo [rail_acceleration_model](file:///c:/Users/Ikaru/Documents/GitHub/mass-driver-simulation/src/rail_acceleration_model.cpp).

## 1. Princípio de Funcionamento: Propulsão de Lorentz Coaxial

A rampa de lançamento do Mass Driver opera sob o princípio de um acelerador coaxial de bobinas síncronas (Coilgun). Ao contrário de um Railgun tradicional de contato por atrito, o Coilgun utiliza a força de Lorentz induzida por campos magnéticos oscilantes e sincronizados para empurrar o payload (embarcado em um invólucro magnético chamado "sabot").

A força axial ($F_z$) exercida sobre o payload magnético é descrita pela interação entre o campo magnético externo induzido pelas bobinas do estator ($B$) e as correntes induzidas ou campos magnéticos do rotor/sabot ($M$):

$$F_z = \int_V \left( \vec{M} \cdot \nabla \right) \vec{B}_z \, dV$$

Em um modelo simplificado unidimensional ao longo do trilho, a aceleração axial é calculada como:

$$F_{\text{mag}}(z, t) = \sum_{k \in \text{bobinas active}} I_k(t) \cdot \frac{\partial M(z)}{\partial z} \cdot \Phi_k(z)$$

Onde:
*   $I_k(t)$ é a corrente elétrica aplicada na bobina $k$.
*   $M(z)$ é o perfil de magnetização ou acoplamento mútuo do sabot.
*   $\Phi_k(z)$ representa a função de distribuição espacial de fluxo magnético da bobina $k$.

## 2. Sequenciamento de Bobinas (Coil Switching) e Sincronização de Fase

Para manter uma aceleração constante, a corrente nas bobinas do estator deve ser alternada (pulsada) em sincronia exata com a posição axial do sabot. A defasagem temporal é modelada pelo parâmetro de fase ($\theta_p$) e é ajustada dinamicamente:

$$\theta_p = \omega_e \cdot t - \kappa \cdot z$$

Onde:
*   $\omega_e$ é a frequência angular de excitação das bobinas.
*   $\kappa$ é o número de onda espacial determinado pelo espaçamento físico das bobinas.

Se o payload se mover mais rápido ou mais devagar do que a onda de campo magnético, ocorre o efeito de **escorregamento de fase** (phase slip). Isso resulta em uma queda drástica de empuxo ou até em forças de frenagem indesejadas (desaceleração eletromagnética).

## 3. Envelope Térmico e Resistência de Materiais
A passagem de correntes elétricas extremas (na ordem de mega-ampères) gera aquecimento Joule massivo nas bobinas e perdas por correntes parasitas no sabot.

O aquecimento residual nas bobinas é dado por:

$$P_{\text{loss}} = I^2 \cdot R(T)$$

Onde a resistência elétrica $R(T)$ é uma função da temperatura absoluta. Se a temperatura de um segmento exceder a temperatura crítica dos supercondutores ($T_{\text{crit}}$), ocorre o fenômeno de **quench**, desativando o segmento magnético para evitar fusão ou danos estruturais. Este comportamento é monitorado pelo [thermal_stress_model](file:///c:/Users/Ikaru/Documents/GitHub/mass-driver-simulation/src/thermal_stress_model.cpp).
