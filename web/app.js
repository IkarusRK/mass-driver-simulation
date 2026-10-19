/**
 * CONJUNÇÃO ORBITAL — MOTOR DE SCROLLYTELLING & ÁUDIO SINTETIZADO
 * Inspirado na arquitetura do Conjunção (conjuncaorp.com.br)
 */

(function () {
  'use strict';

  // =========================================================================
  // 1. ESTADO GLOBAL & ELEMENTOS DO DOM
  // =========================================================================
  const state = {
    audioEnabled: true,
    audioInitialized: false,
    audioMuted: false,
    currentProgress: 0,
    targetProgress: 0,
    velocity: 0,
    mouse: { x: 0, y: 0, targetX: 0, targetY: 0 },
    activeAct: 0,
    shakeAmount: 0,
    shockwaves: [],
  };

  const portal = document.getElementById('experience-portal');
  const btnEnter = document.getElementById('btn-enter');
  const btnAudioToggle = document.getElementById('btn-audio-toggle');
  const iconSoundOn = document.getElementById('icon-sound-on');
  const iconSoundOff = document.getElementById('icon-sound-off');
  const hudVel = document.getElementById('hud-vel');
  const hudAlt = document.getElementById('hud-alt');
  const actItems = document.querySelectorAll('.act-item');
  const actProgressFill = document.getElementById('act-progress');
  const btnReplay = document.getElementById('btn-replay');
  const fxCanvas = document.getElementById('fx-canvas');
  const ctx = fxCanvas.getContext('2d');

  const scenes = [
    { el: document.getElementById('scene-1'), imgWrap: document.querySelector('#scene-1 .scene-image-wrap'), narrative: document.getElementById('narrative-1') },
    { el: document.getElementById('scene-2'), imgWrap: document.querySelector('#scene-2 .scene-image-wrap'), narrative: document.getElementById('narrative-2') },
    { el: document.getElementById('scene-3'), imgWrap: document.querySelector('#scene-3 .scene-image-wrap'), narrative: document.getElementById('narrative-3') },
    { el: document.getElementById('scene-4'), imgWrap: document.querySelector('#scene-4 .scene-image-wrap'), narrative: document.getElementById('narrative-4') },
  ];

  // =========================================================================
  // 2. SINTETIZADOR DE ÁUDIO AMBIENTE (WEB AUDIO API)
  // Gera uma trilha sonora cinematográfica espacial sem dependências externas
  // =========================================================================
  class SpaceSoundtrack {
    constructor() {
      this.ctx = null;
      this.masterGain = null;
      this.droneOsc = null;
      this.droneGain = null;
      this.harmonicOsc = null;
      this.harmonicGain = null;
      this.filter = null;
      this.noiseNode = null;
      this.noiseGain = null;
      this.isStarted = false;
    }

    init() {
      if (this.isStarted) return;
      const AudioCtx = window.AudioContext || window.webkitAudioContext;
      if (!AudioCtx) return;

      this.ctx = new AudioCtx();
      this.masterGain = this.ctx.createGain();
      this.masterGain.gain.setValueAtTime(0.01, this.ctx.currentTime);
      this.masterGain.gain.exponentialRampToValueAtTime(0.7, this.ctx.currentTime + 3);
      this.masterGain.connect(this.ctx.destination);

      // Filtro Lowpass quente e ressonante
      this.filter = this.ctx.createBiquadFilter();
      this.filter.type = 'lowpass';
      this.filter.frequency.setValueAtTime(280, this.ctx.currentTime);
      this.filter.Q.setValueAtTime(4, this.ctx.currentTime);
      this.filter.connect(this.masterGain);

      // Sub-Bass Drone principal (55 Hz - Lá fundamental)
      this.droneOsc = this.ctx.createOscillator();
      this.droneOsc.type = 'sine';
      this.droneOsc.frequency.setValueAtTime(55, this.ctx.currentTime);

      this.droneGain = this.ctx.createGain();
      this.droneGain.gain.setValueAtTime(0.4, this.ctx.currentTime);
      this.droneOsc.connect(this.droneGain);
      this.droneGain.connect(this.filter);
      this.droneOsc.start();

      // Oscilador harmônico etéreo (quinta justa / oitava com detune)
      this.harmonicOsc = this.ctx.createOscillator();
      this.harmonicOsc.type = 'triangle';
      this.harmonicOsc.frequency.setValueAtTime(110, this.ctx.currentTime);

      this.harmonicGain = this.ctx.createGain();
      this.harmonicGain.gain.setValueAtTime(0.2, this.ctx.currentTime);
      this.harmonicOsc.connect(this.harmonicGain);
      this.harmonicGain.connect(this.filter);
      this.harmonicOsc.start();

      // Ruído de sopro cósmico / vento solar (White noise buffer)
      this.setupNoiseGenerator();

      this.isStarted = true;
    }

    setupNoiseGenerator() {
      const bufferSize = this.ctx.sampleRate * 2;
      const noiseBuffer = this.ctx.createBuffer(1, bufferSize, this.ctx.sampleRate);
      const output = noiseBuffer.getChannelData(0);
      for (let i = 0; i < bufferSize; i++) {
        output[i] = Math.random() * 2 - 1;
      }

      const whiteNoise = this.ctx.createBufferSource();
      whiteNoise.buffer = noiseBuffer;
      whiteNoise.loop = true;

      const noiseFilter = this.ctx.createBiquadFilter();
      noiseFilter.type = 'bandpass';
      noiseFilter.frequency.setValueAtTime(400, this.ctx.currentTime);
      noiseFilter.Q.setValueAtTime(1.5, this.ctx.currentTime);

      this.noiseGain = this.ctx.createGain();
      this.noiseGain.gain.setValueAtTime(0.04, this.ctx.currentTime);

      whiteNoise.connect(noiseFilter);
      noiseFilter.connect(this.noiseGain);
      this.noiseGain.connect(this.masterGain);
      whiteNoise.start();
    }

    // Modulação dinâmica da trilha conforme a rolagem do usuário
    updateWithProgress(progress, act) {
      if (!this.isStarted || !this.ctx || state.audioMuted) return;

      const now = this.ctx.currentTime;

      if (act === 0) {
        // Ato I: Silêncio contemplativo, frequências baixas
        this.filter.frequency.setTargetAtTime(260, now, 0.5);
        this.droneOsc.frequency.setTargetAtTime(55, now, 0.5);
        this.noiseGain.gain.setTargetAtTime(0.03, now, 0.5);
      } else if (act === 1) {
        // Ato II: Carga dos capacitores, zunido elétrico ascendente
        const localP = (progress - 0.25) / 0.25;
        const targetFreq = 55 + localP * 120;
        this.droneOsc.frequency.setTargetAtTime(targetFreq, now, 0.1);
        this.filter.frequency.setTargetAtTime(350 + localP * 400, now, 0.2);
        this.noiseGain.gain.setTargetAtTime(0.06 + localP * 0.08, now, 0.2);
      } else if (act === 2) {
        // Ato III: Ignição hipersônica e estrondo de plasma
        this.filter.frequency.setTargetAtTime(850, now, 0.3);
        this.droneOsc.frequency.setTargetAtTime(45, now, 0.2);
        this.noiseGain.gain.setTargetAtTime(0.18, now, 0.2);
      } else if (act === 3) {
        // Ato IV: Santuário orbital pacífico e estelar
        this.filter.frequency.setTargetAtTime(450, now, 0.5);
        this.droneOsc.frequency.setTargetAtTime(82.4, now, 0.5);
        this.harmonicOsc.frequency.setTargetAtTime(164.8, now, 0.5);
        this.noiseGain.gain.setTargetAtTime(0.02, now, 0.5);
      }
    }

    triggerSonicBoom() {
      if (!this.isStarted || !this.ctx || state.audioMuted) return;
      const now = this.ctx.currentTime;
      const boomOsc = this.ctx.createOscillator();
      const boomGain = this.ctx.createGain();

      boomOsc.type = 'sawtooth';
      boomOsc.frequency.setValueAtTime(120, now);
      boomOsc.frequency.exponentialRampToValueAtTime(30, now + 1.2);

      boomGain.gain.setValueAtTime(0.8, now);
      boomGain.gain.exponentialRampToValueAtTime(0.001, now + 1.5);

      boomOsc.connect(boomGain);
      boomGain.connect(this.masterGain);
      boomOsc.start(now);
      boomOsc.stop(now + 1.5);
    }

    toggleMute() {
      if (!this.isStarted || !this.ctx) return;
      state.audioMuted = !state.audioMuted;
      const now = this.ctx.currentTime;
      if (state.audioMuted) {
        this.masterGain.gain.setTargetAtTime(0.001, now, 0.2);
      } else {
        this.masterGain.gain.setTargetAtTime(0.7, now, 0.2);
      }
    }
  }

  const audioEngine = new SpaceSoundtrack();

  // =========================================================================
  // 3. CANVAS DE EFEITOS (PARTÍCULAS CÓSMICAS, GOD RAYS, SHOCKWAVE)
  // =========================================================================
  class FXEngine {
    constructor(canvas, ctx) {
      this.canvas = canvas;
      this.ctx = ctx;
      this.particles = [];
      this.resize();
      this.initParticles();
      window.addEventListener('resize', () => this.resize());
    }

    resize() {
      this.width = this.canvas.width = window.innerWidth;
      this.height = this.canvas.height = window.innerHeight;
    }

    initParticles() {
      const count = window.innerWidth < 768 ? 45 : 90;
      this.particles = [];
      for (let i = 0; i < count; i++) {
        this.particles.push({
          x: Math.random() * this.width,
          y: Math.random() * this.height,
          radius: Math.random() * 2 + 0.5,
          vx: (Math.random() - 0.5) * 0.4,
          vy: -Math.random() * 0.6 - 0.2,
          alpha: Math.random() * 0.7 + 0.2,
          color: Math.random() > 0.4 ? 'rgba(56, 189, 248,' : 'rgba(226, 185, 111,',
        });
      }
    }

    triggerShockwave(x, y) {
      state.shockwaves.push({
        x: x || this.width / 2,
        y: y || this.height / 2,
        radius: 10,
        maxRadius: Math.max(this.width, this.height) * 0.75,
        alpha: 1.0,
      });
    }

    render(progress, act) {
      this.ctx.clearRect(0, 0, this.width, this.height);

      // Renderizar partículas cósmicas / fagulhas de plasma
      const speedMult = act === 2 ? 3.5 : act === 1 ? 2.0 : 1.0;
      for (const p of this.particles) {
        p.x += p.vx * speedMult;
        p.y += p.vy * speedMult;

        if (p.y < 0) {
          p.y = this.height;
          p.x = Math.random() * this.width;
        }
        if (p.x < 0) p.x = this.width;
        if (p.x > this.width) p.x = 0;

        this.ctx.beginPath();
        this.ctx.arc(p.x, p.y, p.radius, 0, Math.PI * 2);
        this.ctx.fillStyle = `${p.color} ${p.alpha})`;
        this.ctx.fill();
      }

      // Renderizar ondas de choque ativas (Shockwaves)
      for (let i = state.shockwaves.length - 1; i >= 0; i--) {
        const sw = state.shockwaves[i];
        sw.radius += 18;
        sw.alpha *= 0.94;

        this.ctx.save();
        this.ctx.beginPath();
        this.ctx.arc(sw.x, sw.y, sw.radius, 0, Math.PI * 2);
        this.ctx.strokeStyle = `rgba(0, 242, 254, ${sw.alpha * 0.8})`;
        this.ctx.lineWidth = 6;
        this.ctx.shadowColor = '#38bdf8';
        this.ctx.shadowBlur = 20;
        this.ctx.stroke();
        this.ctx.restore();

        if (sw.radius >= sw.maxRadius || sw.alpha < 0.01) {
          state.shockwaves.splice(i, 1);
        }
      }

      // Brilho atmosférico sutil no topo e base
      const grad = this.ctx.createLinearGradient(0, 0, 0, this.height);
      if (act === 2) {
        // Brilho quente durante quebra atmosférica
        grad.addColorStop(0, 'rgba(249, 115, 22, 0.08)');
        grad.addColorStop(0.5, 'transparent');
        grad.addColorStop(1, 'rgba(0, 242, 254, 0.06)');
      } else {
        grad.addColorStop(0, 'rgba(56, 189, 248, 0.04)');
        grad.addColorStop(1, 'transparent');
      }
      this.ctx.fillStyle = grad;
      this.ctx.fillRect(0, 0, this.width, this.height);
    }
  }

  const fx = new FXEngine(fxCanvas, ctx);

  // =========================================================================
  // 4. MOTOR DE SCROLLYTELLING & CÂMERA 2.5D
  // =========================================================================
  function smoothstep(min, max, value) {
    const x = Math.max(0, Math.min(1, (value - min) / (max - min)));
    return x * x * (3 - 2 * x);
  }

  function updateScrollytelling() {
    // Ler scroll do navegador normalizado (0.0 a 1.0)
    const maxScroll = document.documentElement.scrollHeight - window.innerHeight;
    state.targetProgress = maxScroll > 0 ? Math.max(0, Math.min(1, window.scrollY / maxScroll)) : 0;

    // Interpolação suave (Lerp inercial)
    state.currentProgress += (state.targetProgress - state.currentProgress) * 0.08;

    // Suavização do movimento do mouse para parallax 3D
    state.mouse.x += (state.mouse.targetX - state.mouse.x) * 0.05;
    state.mouse.y += (state.mouse.targetY - state.mouse.y) * 0.05;

    const p = state.currentProgress;

    // Atualizar barra de progresso da timeline
    if (actProgressFill) {
      actProgressFill.style.height = `${p * 100}%`;
    }

    // Determinar o ato atual (0, 1, 2, 3)
    const actIndex = Math.min(3, Math.floor(p * 4));
    if (actIndex !== state.activeAct) {
      state.activeAct = actIndex;

      // Disparar efeito sonoro e shockwave ao entrar no Ato III (Disparo)
      if (actIndex === 2) {
        audioEngine.triggerSonicBoom();
        fx.triggerShockwave(window.innerWidth / 2, window.innerHeight / 2);
        state.shakeAmount = 14;
      }

      // Atualizar indicadores visuais de atos
      actItems.forEach((item, idx) => {
        item.classList.toggle('active', idx === actIndex);
      });
    }

    // Gerenciar opacidade e câmera 2.5D de cada uma das 4 cenas
    scenes.forEach((scene, idx) => {
      const actStart = idx * 0.25;
      const actEnd = (idx + 1) * 0.25;

      let opacity = 0;
      let localProgress = 0;

      if (p >= actStart && p <= actEnd) {
        // Cena em foco pleno
        localProgress = (p - actStart) / 0.25;
        opacity = 1;
      } else if (p < actStart && p > actStart - 0.08) {
        // Fade in
        opacity = smoothstep(actStart - 0.08, actStart, p);
        localProgress = 0;
      } else if (p > actEnd && p < actEnd + 0.08) {
        // Fade out
        opacity = 1 - smoothstep(actEnd, actEnd + 0.08, p);
        localProgress = 1;
      }

      scene.el.style.opacity = opacity.toFixed(3);
      scene.el.classList.toggle('scene-active', opacity > 0.1);

      if (opacity > 0) {
        // Câmera Dolly: Zoom contínuo para frente e leve inclinação 3D
        const zoom = 1.0 + localProgress * 0.28;
        const tiltX = state.mouse.x * 12;
        const tiltY = state.mouse.y * 8;

        // Tremor de tela (Screen Shake)
        let shakeX = 0;
        let shakeY = 0;
        if (state.shakeAmount > 0.1) {
          shakeX = (Math.random() - 0.5) * state.shakeAmount;
          shakeY = (Math.random() - 0.5) * state.shakeAmount;
        }

        scene.imgWrap.style.transform = `scale(${zoom}) translate3d(${tiltX + shakeX}px, ${tiltY + shakeY}px, 0)`;
      }
    });

    // Diminuir tremor de tela gradualmente
    if (state.shakeAmount > 0) {
      state.shakeAmount *= 0.9;
    }

    // Atualizar Telemetria no HUD
    updateTelemetry(p);

    // Atualizar áudio dinâmico
    audioEngine.updateWithProgress(p, state.activeAct);

    // Renderizar efeitos no Canvas
    fx.render(p, state.activeAct);

    requestAnimationFrame(updateScrollytelling);
  }

  function updateTelemetry(p) {
    let vel = 0;
    let alt = 35;

    if (p < 0.25) {
      vel = p * 4 * 0.5;
      alt = 35 + p * 4 * 10;
    } else if (p < 0.5) {
      const lp = (p - 0.25) / 0.25;
      vel = 0.5 + Math.pow(lp, 2) * 7.95;
      alt = 45 + lp * 8450;
    } else if (p < 0.75) {
      const lp = (p - 0.5) / 0.25;
      vel = 8.45 - lp * 0.4;
      alt = 8500 + lp * 120000;
    } else {
      const lp = (p - 0.75) / 0.25;
      vel = 8.05 - lp * 0.38;
      alt = 128500 + lp * 272700;
    }

    if (hudVel) hudVel.textContent = `VEL: ${vel.toFixed(2)} KM/S`;
    if (hudAlt) {
      if (alt > 1000) {
        hudAlt.textContent = `ALT: ${(alt / 1000).toFixed(1)} KM`;
      } else {
        hudAlt.textContent = `ALT: ${alt.toFixed(0)} M`;
      }
    }
  }

  // =========================================================================
  // 5. EVENTOS E INTERATIVIDADE
  // =========================================================================
  // Clique no Portal de Entrada
  btnEnter.addEventListener('click', () => {
    portal.classList.add('hidden-portal');
    audioEngine.init();
  });

  // Mute / Unmute
  btnAudioToggle.addEventListener('click', () => {
    audioEngine.toggleMute();
    iconSoundOn.classList.toggle('hidden', state.audioMuted);
    iconSoundOff.classList.toggle('hidden', !state.audioMuted);
  });

  // Navegação direta pelos Atos
  actItems.forEach((item) => {
    item.addEventListener('click', () => {
      const act = parseInt(item.getAttribute('data-act'), 10);
      const maxScroll = document.documentElement.scrollHeight - window.innerHeight;
      const targetScroll = act * (maxScroll / 3.8);
      window.scrollTo({ top: targetScroll, behavior: 'smooth' });
    });
  });

  // Replay
  if (btnReplay) {
    btnReplay.addEventListener('click', () => {
      window.scrollTo({ top: 0, behavior: 'smooth' });
    });
  }

  // Rastreamento do mouse para efeito parallax
  window.addEventListener('mousemove', (e) => {
    state.mouse.targetX = (e.clientX / window.innerWidth - 0.5) * 2;
    state.mouse.targetY = (e.clientY / window.innerHeight - 0.5) * 2;
  });

  // Iniciar loop de renderização
  requestAnimationFrame(updateScrollytelling);

})();
