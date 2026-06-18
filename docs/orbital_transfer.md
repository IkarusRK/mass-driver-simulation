# Dinâmica de Inserção e Transferência Orbital

Este documento apresenta a fundamentação teórica de como o módulo [orbital_insertion](file:///c:/Users/Ikaru/Documents/GitHub/mass-driver-simulation/src/orbital_insertion.cpp) estima a transição do payload da trajetória balística suborbital para uma órbita estável de destino.

## 1. Janela de Transferência Orbital (Hohmann-like)

Uma vez que o trilho magnético do Mass Driver acelera o payload a velocidades hipersônicas ($\approx 7.1 \, km/s$) com um ângulo de elevação fixo de $28.5^\circ$, o payload segue uma trajetória balística inicial até atingir seu apogeu projetado ($r_a$). 

No apogeu, a velocidade residual do payload ($v_a$) é menor do que a velocidade necessária para manter uma órbita circular estável ($v_c$). O "déficit de velocidade" ($\Delta v_c$) deve ser compensado por um sistema de propulsão onboard (foguete de inserção orbital) integrado no próprio payload:

$$\Delta v_c = v_c - v_a$$

Onde:
*   A velocidade circular orbital na altitude do apogeu é:
    $$v_c = \sqrt{\frac{G \cdot M_{\oplus}}{r_a}}$$
*   A velocidade residual no apogeu (obtida via conservação de momento angular após saída da atmosfera) é:
    $$v_a = \frac{r_e \cdot v_e \cdot \cos(\theta_e)}{r_a}$$
    (onde os subscritos $e$ correspondem às condições na saída da atmosfera).

## 2. Janela de Lançamento e Alinhamento Orbital

O alinhamento plano-orbital é determinado pela rotação da Terra e a longitude do nodo ascendente da órbita de destino ($\Omega$). A janela de lançamento ideal ocorre quando o vetor de velocidade de saída do lançador (azimute de lançamento $\beta$) aponta diretamente para o plano orbital alvo.

O ângulo de inclinação orbital resultante ($i$) é dado por:

$$\cos(i) = \cos(\phi_{\text{lat}}) \cdot \sin(\beta)$$

Dado que a rampa equatorial está localizada a $-2.34^\circ$ de latitude (Alcântara) e o azimute é $90.0^\circ$ (Leste), a inclinação mínima teórica que o Mass Driver atinge diretamente é de aproximadamente $2.34^\circ$. Para alcançar inclinações mais elevadas (como os $51.64^\circ$ especificados em [payload_specs.json](file:///c:/Users/Ikaru/Documents/GitHub/mass-driver-simulation/config/payload_specs.json)), a simulação calcula o tempo de espera até que a rotação da Terra alinhe o plano orbital alvo com o local do lançador, além de quantificar o empuxo vetorial necessário para a correção de inclinação ("plane change") pós-lançamento.

## 3. Limitações e Simplificações do Modelo
1. **Sem Perturbações Orbitais**: Não são modeladas perturbações de corpo n (como a influência da Lua) nem o efeito de achatamento terrestre ($J_2$).
2. **Impulso Instantâneo**: O disparo de circularização orbital no apogeu é modelado como uma queima impulsiva instantânea ($\Delta v$ delta-função).
