#ifndef WEBPAGE_H
#define WEBPAGE_H

#include <Arduino.h>

const char PAGE_HTML[] PROGMEM = R"HTMLPAGE(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no, viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<title>Controle de Servos</title>
<link id="appIconLink" rel="apple-touch-icon" href="">
<link id="appFaviconLink" rel="icon" href="">
<style>
  /* ============================================================
     Sistema de design: todas as cores/raios/sombras da interface
     ficam centralizados aqui como variaveis CSS, pra manter uma
     aparencia consistente e facil de ajustar em um lugar so.
     ============================================================ */
  :root {
    color-scheme: dark;
    --bg: #090b10;              /* fundo principal, quase preto */
    --bg-elevated: #12151d;     /* fundo de overlays em tela cheia */
    --bg-card: #171b25;         /* cartoes/linhas de lista */
    --bg-card-hover: #1e2330;   /* estado pressionado dos cartoes */
    --bg-input: #161a23;        /* campos de formulario */
    --border: #262c3a;          /* bordas sutis */
    --text: #f1f4f8;            /* texto principal */
    --text-muted: #8992a6;      /* texto secundario/legendas */
    --accent: #4f7cff;          /* azul principal */
    --accent-2: #8b5cf6;        /* roxo, usado em gradientes */
    --accent-grad: linear-gradient(135deg, var(--accent), var(--accent-2));
    --danger: #ff6b6b;
    --danger-bg: #3a1620;
    --radius-lg: 20px;
    --radius: 14px;
    --radius-sm: 10px;
    --shadow-lg: 0 20px 50px rgba(0,0,0,0.5);
    --shadow: 0 10px 24px rgba(0,0,0,0.35);
  }

  /* Reset basico + comportamento de app (sem scroll de pagina, sem
     selecionar texto sem querer, sem highlight azul ao tocar) */
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  html, body {
    margin: 0; padding: 0; height: 100%; width: 100%;
    background: var(--bg); color: var(--text);
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
    letter-spacing: 0.1px;
    overscroll-behavior: none; user-select: none; overflow: hidden;
  }
  #app { position: fixed; inset: 0; }
  #scene-container { position: absolute; inset: 0; touch-action: none; }
  #scene-container canvas { display: block; width: 100%; height: 100%; }

  /* Botoes redondos flutuantes (menu, play global) */
  .round-btn {
    position: absolute; z-index: 8;
    width: 46px; height: 46px; border-radius: 50%;
    background: rgba(23,27,37,0.8); color: #fff; border: 1px solid rgba(255,255,255,0.08);
    box-shadow: var(--shadow);
    display: flex; align-items: center; justify-content: center;
    -webkit-backdrop-filter: blur(12px); backdrop-filter: blur(12px);
    transition: transform 0.15s ease, background 0.15s ease;
  }
  .round-btn:active { transform: scale(0.92); background: rgba(30,35,48,0.9); }
  #menuBtn {
    top: calc(env(safe-area-inset-top) + 12px);
    left: calc(env(safe-area-inset-left) + 12px);
  }
  #playExecutionsBtn {
    top: calc(env(safe-area-inset-top) + 12px);
    right: calc(env(safe-area-inset-right) + 12px);
  }

  /* Menu principal em tela cheia */
  #menuOverlay {
    position: absolute; inset: 0; z-index: 20;
    background: var(--bg-elevated);
    display: flex; flex-direction: column;
  }
  #menuOverlay.hidden { display: none; }
  .menu-list {
    flex: 1; overflow-y: auto; -webkit-overflow-scrolling: touch;
    padding: 10px 16px calc(env(safe-area-inset-bottom) + 24px) 16px;
  }
  .menu-item-full {
    display: block; width: 100%; text-align: left; background: var(--bg-card);
    border: 1px solid var(--border);
    color: var(--text); padding: 16px; border-radius: var(--radius); font-size: 16px; font-weight: 600;
    margin-bottom: 10px; transition: background 0.15s ease;
  }
  .menu-item-full:active { background: var(--bg-card-hover); }

  /* Chip que aparece ao selecionar um servo, com o botao "abrir" */
  #openChip {
    position: absolute; z-index: 6;
    right: calc(env(safe-area-inset-right) + 12px);
    bottom: calc(env(safe-area-inset-bottom) + 12px);
    display: flex; align-items: center; gap: 8px;
    background: rgba(23,27,37,0.9); padding: 10px 16px; border-radius: 999px;
    font-size: 14px; font-weight: 600; box-shadow: var(--shadow);
    border: 1px solid rgba(255,255,255,0.08);
  }
  #openChip.hidden { display: none; }
  #openChipDot { width: 12px; height: 12px; border-radius: 50%; flex-shrink: 0; }

  /* Painel de controle do servo selecionado */
  #panel {
    position: absolute; z-index: 6;
    left: 12px; right: 12px;
    bottom: calc(env(safe-area-inset-bottom) + 12px);
    background: rgba(18,21,29,0.94);
    -webkit-backdrop-filter: blur(16px); backdrop-filter: blur(16px);
    border-radius: var(--radius-lg); padding: 16px;
    border: 1.5px solid var(--accent);
    box-shadow: var(--shadow-lg);
    display: flex; flex-direction: column; gap: 10px;
    max-width: 420px; margin: 0 auto;
    overflow-y: auto; -webkit-overflow-scrolling: touch;
  }
  #panel.hidden { display: none; }
  .panel-header { display: flex; align-items: center; gap: 8px; }
  .panel-title { font-size: 17px; font-weight: 700; flex: 1; letter-spacing: 0.2px; }
  .mini-icon-btn {
    width: 34px; height: 34px; border-radius: 50%; background: var(--bg-card-hover); color: #fff;
    border: none; display: flex; align-items: center; justify-content: center;
    padding: 0; flex-shrink: 0; transition: background 0.15s ease;
  }
  .mini-icon-btn:active { background: #141822; }

  /* Formularios: linhas, grupos, campos e botoes usados em toda a interface */
  .row { display: flex; gap: 8px; align-items: center; }
  .group { flex: 1; }
  label { display: block; font-size: 12px; color: var(--text-muted); margin-bottom: 4px; font-weight: 500; }
  input[type=number], input[type=text], select {
    width: 100%; padding: 10px; border-radius: var(--radius-sm); border: 1px solid var(--border);
    background: var(--bg-input); color: #fff; font-size: 16px;
  }
  button {
    padding: 11px 16px; border-radius: var(--radius-sm); border: none;
    background: var(--accent-grad); color: #fff; font-weight: 700; font-size: 14px;
    box-shadow: 0 4px 14px rgba(79,124,255,0.3);
    transition: transform 0.12s ease, opacity 0.12s ease;
  }
  button:active { transform: scale(0.97); opacity: 0.9; }
  input[type=range] { width: 100%; accent-color: var(--accent); }
  .editable-val {
    color: #fff; cursor: pointer;
    text-decoration: underline dotted; text-underline-offset: 3px;
  }
  .inline-value-input {
    width: 74px; padding: 2px 6px; border-radius: 6px; border: 1px solid var(--accent);
    background: var(--bg-input); color: #fff; font-size: 13px; display: inline-block;
    margin-left: 4px;
  }

  /* No modo paisagem, o painel vira uma faixa lateral em vez de ocupar
     a largura toda embaixo da tela */
  @media (orientation: landscape) {
    #panel {
      left: auto; width: 300px; max-width: 300px;
      right: calc(env(safe-area-inset-right) + 12px);
      top: calc(env(safe-area-inset-top) + 12px);
      bottom: calc(env(safe-area-inset-bottom) + 12px);
      margin: 0; gap: 8px; padding: 12px;
    }
  }

  /* Telas em tela cheia (configurar servos) */
  #configOverlay {
    position: absolute; inset: 0; z-index: 12;
    background: var(--bg-elevated);
    display: flex; flex-direction: column;
  }
  #configOverlay.hidden { display: none; }
  .overlay-header {
    display: flex; align-items: center; gap: 10px;
    padding: calc(env(safe-area-inset-top) + 14px) 16px 14px 16px;
    border-bottom: 1px solid var(--border);
  }
  .overlay-header .title { font-size: 17px; font-weight: 700; flex: 1; letter-spacing: 0.2px; }
  .text-btn {
    background: none; border: none; color: var(--accent); font-weight: 700; font-size: 14px; padding: 6px 4px;
  }
  .text-btn.hidden { visibility: hidden; }

  #slotListView, #slotEditView {
    flex: 1; overflow-y: auto; -webkit-overflow-scrolling: touch;
    padding: 14px 16px calc(env(safe-area-inset-bottom) + 24px) 16px;
  }
  #slotEditView.hidden, #slotListView.hidden { display: none; }
  #slotEditView { display: flex; flex-direction: column; gap: 12px; }

  /* Linha generica de lista, reaproveitada em servos/caminhos/execucoes */
  .slot-row {
    display: flex; align-items: center; gap: 12px;
    padding: 13px; border-radius: var(--radius); background: var(--bg-card); margin-bottom: 10px;
    border: 1px solid var(--border);
  }
  .slot-swatch { width: 30px; height: 30px; border-radius: 50%; flex-shrink: 0; box-shadow: 0 0 0 3px rgba(255,255,255,0.06); }
  .slot-info { flex: 1; }
  .slot-name { font-weight: 700; font-size: 15px; }
  .slot-sub { font-size: 12px; color: var(--text-muted); margin-top: 2px; }

  #addServoBtn { width: 100%; margin-top: 4px; }
  #addServoBtn.hidden { display: none; }

  /* Seletor de cor: campo clicavel que abre swatches + matiz + quadrado */
  .color-field-preview {
    width: 100%; height: 42px; border-radius: var(--radius-sm); border: 1px solid var(--border);
    cursor: pointer; box-shadow: inset 0 0 0 1px rgba(255,255,255,0.04);
  }
  #colorPickerPopup {
    background: var(--bg-card); border: 1px solid var(--border);
    border-radius: var(--radius); padding: 12px; margin-top: 8px;
    display: flex; flex-direction: column; gap: 10px;
  }
  #colorPickerPopup.hidden { display: none; }
  .swatch-row { display: flex; flex-wrap: wrap; gap: 6px; }
  .quick-swatch {
    width: 28px; height: 28px; border-radius: 8px; border: 1px solid rgba(255,255,255,0.2);
    cursor: pointer; flex-shrink: 0;
  }
  #huebar {
    position: relative; height: 24px; border-radius: 12px;
    background: linear-gradient(to right, #ff0000, #ffff00, #00ff00, #00ffff, #0000ff, #ff00ff, #ff0000);
    touch-action: none;
  }
  #hueHandle {
    position: absolute; top: 50%; width: 24px; height: 24px; border-radius: 50%;
    border: 3px solid #fff; box-shadow: 0 1px 5px rgba(0,0,0,0.6);
    transform: translate(-50%, -50%); pointer-events: none;
  }
  #satValSquare {
    position: relative; width: 100%; aspect-ratio: 1 / 1; border-radius: var(--radius-sm);
    touch-action: none; overflow: hidden;
  }
  #satValHandle {
    position: absolute; width: 22px; height: 22px; border-radius: 50%;
    border: 3px solid #fff; box-shadow: 0 1px 5px rgba(0,0,0,0.6);
    transform: translate(-50%, -50%); pointer-events: none;
  }

  /* Tela do manual, com o botao de link pro GitHub no topo */
  #manualOverlay {
    position: absolute; inset: 0; z-index: 12;
    background: var(--bg-elevated);
    display: flex; flex-direction: column;
  }
  #manualOverlay.hidden { display: none; }
  #manualBody {
    flex: 1; overflow-y: auto; -webkit-overflow-scrolling: touch;
    padding: 14px 16px calc(env(safe-area-inset-bottom) + 24px) 16px;
  }
  .manual-github-btn {
    display: flex; align-items: center; justify-content: center; gap: 8px;
    background: var(--bg-card); color: var(--text); text-decoration: none;
    border: 1px solid var(--border);
    padding: 12px 16px; border-radius: var(--radius); font-weight: 700; font-size: 14px;
    margin-bottom: 16px;
  }
  .manual-github-btn:active { background: var(--bg-card-hover); }
  .manual-section { margin-bottom: 18px; }
  .manual-section h3 { font-size: 15px; margin: 0 0 6px 0; color: #fff; }
  .manual-section p { font-size: 13px; line-height: 1.5; color: var(--text-muted); margin: 0 0 6px 0; }

  #cfgRemoveBtn { background: var(--danger-bg); color: var(--danger); box-shadow: none; }
  #cfgRemoveBtn.hidden { display: none; }
  #cfgRemoveBtn:active { background: #2c1017; }

  /* ------------------------------------------------------------
     Pagina inicial: fundo com esquematico de servo (SVG, ver o
     HTML logo abaixo), so titulo + botao de entrar, sem paragrafos
     de texto -- o link de WiFi so aparece se precisar.
     ------------------------------------------------------------ */
  #homePage {
    position: absolute; inset: 0; z-index: 25;
    background: radial-gradient(ellipse at 50% 30%, #10131c 0%, var(--bg) 70%);
    display: flex; align-items: center; justify-content: center;
    overflow: hidden;
  }
  #homePage.hidden { display: none; }
  #homeSchematic {
    position: absolute; inset: 0; z-index: 0;
    width: 100%; height: 100%;
    display: flex; align-items: center; justify-content: center;
    opacity: 0.16; pointer-events: none;
  }
  #homeSchematic svg { width: min(120vw, 900px); height: auto; }
  #homeContent {
    position: relative; z-index: 1;
    display: flex; flex-direction: column; align-items: center; gap: 22px;
    padding: 24px;
  }
  #homePage h1 {
    font-size: 26px; margin: 0; text-align: center; font-weight: 700;
    letter-spacing: 0.5px;
    background: var(--accent-grad); -webkit-background-clip: text; background-clip: text;
    color: transparent;
  }
  #startSimBtn { padding: 17px 40px; font-size: 16px; border-radius: var(--radius); }
  #wifiSetupToggle {
    background: none; color: var(--text-muted); font-weight: 500; font-size: 13px;
    text-decoration: underline; box-shadow: none; padding: 6px;
  }
  #wifiSetupToggle.hidden { display: none; }
  #wifiSetupSection { display: flex; flex-direction: column; align-items: center; gap: 12px; }
  #wifiSetupSection.hidden { display: none; }
  #wifiSetupMsg { font-size: 12px; color: var(--text-muted); text-align: center; max-width: 300px; margin: 0; }

  .secondary { background: var(--bg-card-hover); box-shadow: none; }
  .secondary:active { background: #141822; }
  .danger { background: var(--danger-bg); color: var(--danger); box-shadow: none; }
  .danger:active { background: #2c1017; }
  .checkbox-row { display: flex; align-items: center; gap: 8px; font-size: 14px; color: var(--text); }
  .checkbox-row input[type=checkbox] { width: auto; accent-color: var(--accent); }

  #pathOverlay {
    position: absolute; inset: 0; z-index: 12;
    background: var(--bg-elevated);
    display: flex; flex-direction: column;
  }
  #pathOverlay.hidden { display: none; }
  #pathListView, #pathStepsView, #stepEditView {
    flex: 1; overflow-y: auto; -webkit-overflow-scrolling: touch;
    padding: 14px 16px calc(env(safe-area-inset-bottom) + 24px) 16px;
  }
  #pathListView.hidden, #pathStepsView.hidden, #stepEditView.hidden { display: none; }
  #pathStepsView { display: flex; flex-direction: column; gap: 12px; }
  #stepEditView { display: flex; flex-direction: column; gap: 12px; }
  .step-actions { display: flex; gap: 4px; flex-shrink: 0; }
  .step-actions .mini-icon-btn { width: 30px; height: 30px; font-size: 12px; }

  #execOverlay {
    position: absolute; inset: 0; z-index: 12;
    background: var(--bg-elevated);
    display: flex; flex-direction: column;
  }
  #execOverlay.hidden { display: none; }
  #execListView, #execStepsView, #execStepEditView {
    flex: 1; overflow-y: auto; -webkit-overflow-scrolling: touch;
    padding: 14px 16px calc(env(safe-area-inset-bottom) + 24px) 16px;
  }
  #execListView.hidden, #execStepsView.hidden, #execStepEditView.hidden { display: none; }
  #execStepsView { display: flex; flex-direction: column; gap: 12px; }
  #execStepEditView { display: flex; flex-direction: column; gap: 12px; }

  #panelPathRow.hidden { display: none; }

  #fileViewOverlay {
    position: absolute; inset: 0; z-index: 12;
    background: var(--bg-elevated);
    display: flex; flex-direction: column;
  }
  #fileViewOverlay.hidden { display: none; }
  #fileViewBody {
    flex: 1; overflow-y: auto; -webkit-overflow-scrolling: touch;
    padding: 14px 16px calc(env(safe-area-inset-bottom) + 24px) 16px;
    display: flex; flex-direction: column; gap: 14px;
  }
  .file-pre {
    background: var(--bg-card); border: 1px solid var(--border);
    border-radius: var(--radius-sm); padding: 10px; margin: 0;
    font-family: ui-monospace, Menlo, Consolas, monospace; font-size: 12px;
    color: var(--text); white-space: pre-wrap; word-break: break-word;
  }
</style>
</head>
<body>
<div id="app">
  <div id="scene-container"></div>

  <button id="menuBtn" class="round-btn" title="Menu">
    <svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"><line x1="3" y1="6" x2="21" y2="6"/><line x1="3" y1="12" x2="21" y2="12"/><line x1="3" y1="18" x2="21" y2="18"/></svg>
  </button>

  <button id="playExecutionsBtn" class="round-btn" title="Reproduzir execucoes">
    <svg id="playExecIcon" width="16" height="16" viewBox="0 0 24 24" fill="currentColor"><polygon points="6,4 20,12 6,20"/></svg>
    <svg id="stopExecIcon" width="16" height="16" viewBox="0 0 24 24" fill="currentColor" style="display:none;"><rect x="6" y="6" width="12" height="12"/></svg>
  </button>

  <div id="menuOverlay" class="hidden">
    <div class="overlay-header">
      <button id="menuBackBtn" class="text-btn">&larr; Voltar</button>
      <span class="title">Menu</span>
      <span style="width:60px;"></span>
    </div>
    <div class="menu-list">
      <button class="menu-item-full" id="menuConfigBtn">Configurar servos</button>
      <button class="menu-item-full" id="menuPathBtn">Configurar caminho</button>
      <button class="menu-item-full" id="menuExecBtn">Configurar execucao de caminhos</button>
      <button class="menu-item-full" id="menuOpenFileBtn">Abrir arquivo</button>
      <button class="menu-item-full" id="menuExportBtn">Exportar configuracao</button>
      <button class="menu-item-full" id="menuImportBtn">Importar configuracao</button>
      <input type="file" id="importFileInput" accept="application/json" style="display:none;">
      <button class="menu-item-full" id="menuWifiSetupBtn">Reconfigurar WiFi</button>
      <button class="menu-item-full" id="menuManualBtn">Manual</button>
      <button class="menu-item-full" id="menuSimBtn">Modo simulacao: <span id="simStateLabel">Desligado</span></button>
      <button class="menu-item-full" id="menuExitBtn">Sair</button>
    </div>
  </div>

  <div id="homePage">
    <!-- Esquematico minimalista de um servo, so linhas (estilo desenho
         tecnico), usado como textura de fundo com opacidade baixa. -->
    <div id="homeSchematic">
      <svg viewBox="0 0 400 400" fill="none" xmlns="http://www.w3.org/2000/svg" stroke="#ffffff" stroke-width="1.4">
        <!-- corpo principal -->
        <rect x="120" y="150" width="160" height="150" rx="10"/>
        <!-- tampa das engrenagens -->
        <rect x="108" y="126" width="184" height="26" rx="6"/>
        <!-- base -->
        <rect x="114" y="300" width="172" height="16" rx="4"/>
        <!-- abas de fixacao, esquerda e direita -->
        <rect x="70" y="182" width="50" height="18" rx="3"/>
        <rect x="280" y="182" width="50" height="18" rx="3"/>
        <circle cx="82" cy="191" r="4"/>
        <circle cx="318" cy="191" r="4"/>
        <!-- eixo de saida -->
        <circle cx="164" cy="112" r="12"/>
        <!-- braco (horn), rotacionado -->
        <g transform="rotate(-24 164 112)">
          <line x1="164" y1="112" x2="164" y2="40" stroke-width="10" stroke-linecap="round" opacity="0.9"/>
          <circle cx="164" cy="56" r="3.2"/>
          <circle cx="164" cy="76" r="3.2"/>
          <circle cx="164" cy="96" r="3.2"/>
        </g>
        <!-- linhas de cota, pro clima de desenho tecnico -->
        <line x1="120" y1="330" x2="280" y2="330" stroke-width="0.8" stroke-dasharray="4 4" opacity="0.6"/>
        <line x1="120" y1="322" x2="120" y2="338" stroke-width="0.8" opacity="0.6"/>
        <line x1="280" y1="322" x2="280" y2="338" stroke-width="0.8" opacity="0.6"/>
        <line x1="40" y1="150" x2="40" y2="300" stroke-width="0.8" stroke-dasharray="4 4" opacity="0.6"/>
        <line x1="32" y1="150" x2="48" y2="150" stroke-width="0.8" opacity="0.6"/>
        <line x1="32" y1="300" x2="48" y2="300" stroke-width="0.8" opacity="0.6"/>
      </svg>
    </div>

    <div id="homeContent">
      <h1>Controle de Servos</h1>
      <div id="homeNormalContent">
        <button id="startSimBtn">Iniciar simulacao</button>
      </div>
      <button id="wifiSetupToggle" class="hidden">Configurar rede WiFi</button>
      <div id="wifiSetupSection" class="hidden">
        <div class="group" style="width:100%; max-width:320px;">
          <label>Rede WiFi (SSID)</label>
          <input type="text" id="wifiSsidInput" placeholder="Nome da rede" autocapitalize="none" autocorrect="off">
        </div>
        <button id="wifiScanBtn" class="secondary" style="width:100%; max-width:320px;">Procurar redes por perto</button>
        <div id="wifiScanResults" style="width:100%; max-width:320px;"></div>
        <div class="group" style="width:100%; max-width:320px;">
          <label>Senha</label>
          <input type="text" id="wifiPassInput" placeholder="Senha da rede">
        </div>
        <button id="wifiSaveBtn">Conectar</button>
        <p id="wifiSetupMsg"></p>
      </div>
    </div>
  </div>

  <div id="manualOverlay" class="hidden">
    <div class="overlay-header">
      <button id="manualBackBtn" class="text-btn">&larr; Voltar</button>
      <span class="title">Manual</span>
      <span style="width:60px;"></span>
    </div>
    <div id="manualBody"></div>
  </div>

  <div id="fileViewOverlay" class="hidden">
    <div class="overlay-header">
      <span class="title">Arquivo</span>
      <button id="fileViewCloseBtn" class="text-btn">Fechar</button>
    </div>
    <div id="fileViewBody">
      <div class="group">
        <label>/servos</label>
        <pre id="fileViewServos" class="file-pre"></pre>
      </div>
      <div class="group">
        <label>/paths</label>
        <pre id="fileViewPaths" class="file-pre"></pre>
      </div>
    </div>
  </div>

  <div id="openChip" class="hidden">
    <span id="openChipDot"></span>
    <span id="openChipLabel">Abrir</span>
  </div>

  <div id="panel" class="hidden">
    <div class="panel-header">
      <div class="panel-title" id="panelTitle">Servo</div>
      <button id="focusBtn" class="mini-icon-btn" title="Aproximar camera">
        <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round"><circle cx="11" cy="11" r="7"/><line x1="21" y1="21" x2="16.2" y2="16.2"/></svg>
      </button>
      <button id="hidePanelBtn" class="mini-icon-btn" title="Fechar">
        <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round"><line x1="5" y1="5" x2="19" y2="19"/><line x1="19" y1="5" x2="5" y2="19"/></svg>
      </button>
    </div>
    <div class="row">
      <div class="group">
        <label>Posicao atual: <span id="posSliderReadout">0</span>&deg;</label>
        <input type="range" id="posSlider" min="0" max="180" value="0">
      </div>
    </div>
    <div class="row">
      <div class="group">
        <label>Mover para (absoluto): <span id="absVal" class="editable-val">0</span>&deg;</label>
        <input type="range" id="absInput" min="0" max="180" value="0">
      </div>
      <button id="absBtn">Ir</button>
    </div>
    <div class="row">
      <button id="homePosBtn" class="secondary" style="width:100%;">Posicao inicial (0&deg;)</button>
    </div>
    <div class="row">
      <div class="group">
        <label>Mover relativo: <span id="relVal" class="editable-val">10</span>&deg;</label>
        <input type="range" id="relInput" min="-180" max="180" value="10">
      </div>
      <button id="relBtn">Mover</button>
    </div>
    <div class="row">
      <div class="group">
        <label>Velocidade: <span id="spdVal">60</span>&deg;/s</label>
        <input type="range" id="spdInput" min="1" max="300" value="60">
      </div>
    </div>

    <div id="panelPathRow" class="hidden">
      <div class="group">
        <label>Caminho</label>
        <select id="panelPathSelect"></select>
      </div>
      <div id="panelPathControls" class="hidden">
        <div class="slot-sub" id="panelPathInfo"></div>
        <div class="row">
          <button id="playPathBtn" class="mini-icon-btn" title="Play">
            <svg id="playIcon" width="14" height="14" viewBox="0 0 24 24" fill="currentColor"><polygon points="6,4 20,12 6,20"/></svg>
            <svg id="stopIcon" width="14" height="14" viewBox="0 0 24 24" fill="currentColor" style="display:none;"><rect x="6" y="6" width="12" height="12"/></svg>
          </button>
          <select id="panelRepeatMode" style="flex:1;">
            <option value="none">Uma vez</option>
            <option value="loop">Repetir</option>
            <option value="pingpong">Ida e volta</option>
          </select>
        </div>
        <div class="row">
          <div class="group">
            <label>Repeticoes: <span id="panelRepeatCountVal" class="editable-val">1</span></label>
            <input type="range" id="panelRepeatCount" min="1" max="50" value="1">
          </div>
          <label class="checkbox-row"><input type="checkbox" id="panelInfinite"> Infinito</label>
        </div>
      </div>
    </div>
  </div>

  <div id="configOverlay" class="hidden">
    <div class="overlay-header">
      <button id="configBackBtn" class="text-btn hidden">&larr; Voltar</button>
      <span class="title" id="configTitle">Configurar servos</span>
      <button id="configCloseBtn" class="text-btn">Fechar</button>
    </div>

    <div id="slotListView"></div>

    <div id="slotEditView" class="hidden">
      <div class="group">
        <label>Nome</label>
        <input type="text" id="cfgName" maxlength="16" placeholder="Ex: Garra">
      </div>
      <div class="group">
        <label>Pino digital (PWM)</label>
        <select id="cfgPin"></select>
      </div>
      <div class="group">
        <label>Posicao no espaco 3D</label>
        <select id="cfgPosition"></select>
      </div>
      <div class="group">
        <label>Cor</label>
        <div id="colorFieldPreview" class="color-field-preview"></div>
        <div id="colorPickerPopup" class="hidden">
          <div class="swatch-row" id="quickSwatches"></div>
          <div id="huebar"><div id="hueHandle"></div></div>
          <div id="satValSquare"><div id="satValHandle"></div></div>
          <button id="colorPickerDoneBtn" class="secondary">Fechar</button>
        </div>
      </div>
      <div class="group">
        <label>Angulo minimo: <span id="cfgMinAngleVal" class="editable-val">0</span>&deg;</label>
        <input type="range" id="cfgMinAngle" min="0" max="180" value="0">
      </div>
      <div class="group">
        <label>Angulo maximo: <span id="cfgMaxAngleVal" class="editable-val">180</span>&deg;</label>
        <input type="range" id="cfgMaxAngle" min="0" max="180" value="180">
      </div>
      <div class="row">
        <button id="cfgSaveBtn">Salvar</button>
        <button id="cfgRemoveBtn" class="danger">Remover</button>
      </div>
    </div>
  </div>

  <div id="pathOverlay" class="hidden">
    <div class="overlay-header">
      <button id="pathBackBtn" class="text-btn hidden">&larr; Voltar</button>
      <span class="title" id="pathTitle">Configurar caminho</span>
      <button id="pathCloseBtn" class="text-btn">Fechar</button>
    </div>

    <div id="pathListView"></div>

    <div id="pathStepsView" class="hidden">
      <div class="group">
        <label>Nome do caminho</label>
        <input type="text" id="pathNameInput" maxlength="24" placeholder="Ex: Acenar">
      </div>
      <div id="pathStepsList"></div>
      <div class="row">
        <button id="addMoveStepBtn" class="secondary">+ Posicao</button>
        <button id="addWaitStepBtn" class="secondary">+ Pausa</button>
      </div>
      <div class="row">
        <button id="pathSaveBtn">Salvar caminho</button>
        <button id="pathRemoveBtn" class="danger">Remover caminho</button>
      </div>
    </div>

    <div id="stepEditView" class="hidden">
      <div class="group">
        <label>Tipo de passo</label>
        <select id="stepType">
          <option value="move">Movimento</option>
          <option value="wait">Pausa</option>
        </select>
      </div>
      <div class="group" id="stepModeGroup">
        <label>Tipo de posicao</label>
        <select id="stepMode">
          <option value="abs">Absoluto (ir ate X graus)</option>
          <option value="rel">Relativo (mover X graus)</option>
        </select>
      </div>
      <div class="group" id="stepValueGroup">
        <label>Valor: <span id="stepValueVal" class="editable-val">90</span>&deg;</label>
        <input type="range" id="stepValue" min="0" max="180" value="90">
        <button id="captureStepBtn" class="secondary" style="width:100%; margin-top:8px;">Capturar posicao atual</button>
      </div>
      <div class="group" id="stepSpeedGroup">
        <label>Velocidade: <span id="stepSpeedVal">60</span>&deg;/s</label>
        <input type="range" id="stepSpeed" min="1" max="300" value="60">
      </div>
      <div class="group" id="stepWaitGroup" style="display:none;">
        <label>Duracao da pausa: <span id="stepWaitVal" class="editable-val">1000</span>ms</label>
        <input type="range" id="stepWait" min="0" max="10000" step="100" value="1000">
      </div>
      <div class="row">
        <button id="stepSaveBtn">Salvar passo</button>
        <button id="stepRemoveBtn" class="danger">Remover</button>
      </div>
    </div>
  </div>

  <div id="execOverlay" class="hidden">
    <div class="overlay-header">
      <button id="execBackBtn" class="text-btn hidden">&larr; Voltar</button>
      <span class="title" id="execTitle">Configurar execucao de caminhos</span>
      <button id="execCloseBtn" class="text-btn">Fechar</button>
    </div>

    <div id="execListView"></div>

    <div id="execStepsView" class="hidden">
      <div id="execStepsList"></div>
      <div class="row">
        <button id="addExecPathBtn" class="secondary">+ Caminho</button>
        <button id="addExecDelayBtn" class="secondary">+ Delay</button>
      </div>
      <div class="row">
        <label class="checkbox-row"><input type="checkbox" id="execRepeat"> Repetir execucao</label>
      </div>
      <div class="row">
        <button id="execSaveBtn">Salvar execucao</button>
        <button id="execClearBtn" class="danger">Limpar execucao</button>
      </div>
    </div>

    <div id="execStepEditView" class="hidden">
      <div class="group" id="execStepPathGroup">
        <label>Caminho</label>
        <select id="execStepPathSelect"></select>
      </div>
      <div class="group" id="execStepDelayGroup" style="display:none;">
        <label>Duracao do delay: <span id="execStepDelayVal" class="editable-val">1000</span>ms</label>
        <input type="range" id="execStepDelay" min="0" max="10000" step="100" value="1000">
      </div>
      <div class="row">
        <button id="execStepSaveBtn">Salvar</button>
        <button id="execStepRemoveBtn" class="danger">Remover</button>
      </div>
    </div>
  </div>
</div>

<script src="https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js"></script>
<script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/controls/OrbitControls.js"></script>
<script>
(function () {
  // Gera um icone proprio (rodinha/servo estilizado) num canvas e usa como
  // apple-touch-icon / favicon -- nao depende de nenhum arquivo de imagem
  // externo, so roda uma vez no carregamento da pagina.
  function setupAppIcon() {
    function roundRect(ctx, x, y, w, h, r) {
      ctx.beginPath();
      ctx.moveTo(x + r, y);
      ctx.arcTo(x + w, y, x + w, y + h, r);
      ctx.arcTo(x + w, y + h, x, y + h, r);
      ctx.arcTo(x, y + h, x, y, r);
      ctx.arcTo(x, y, x + w, y, r);
      ctx.closePath();
    }
    var size = 180;
    var canvas = document.createElement('canvas');
    canvas.width = size; canvas.height = size;
    var ctx = canvas.getContext('2d');

    ctx.fillStyle = '#0e1116';
    roundRect(ctx, 0, 0, size, size, size * 0.22);
    ctx.fill();

    ctx.fillStyle = '#2a6df4';
    roundRect(ctx, size * 0.26, size * 0.34, size * 0.48, size * 0.42, size * 0.07);
    ctx.fill();

    ctx.fillStyle = '#14181f';
    roundRect(ctx, size * 0.24, size * 0.27, size * 0.52, size * 0.11, size * 0.04);
    ctx.fill();

    ctx.save();
    ctx.translate(size * 0.44, size * 0.28);
    ctx.rotate(-Math.PI / 5);
    ctx.fillStyle = '#f2f2f2';
    roundRect(ctx, -size * 0.055, -size * 0.30, size * 0.11, size * 0.32, size * 0.05);
    ctx.fill();
    ctx.restore();

    ctx.beginPath();
    ctx.arc(size * 0.44, size * 0.28, size * 0.045, 0, Math.PI * 2);
    ctx.fillStyle = '#2b2f36';
    ctx.fill();

    var dataUrl = canvas.toDataURL('image/png');
    var iconLink = document.getElementById('appIconLink');
    var faviconLink = document.getElementById('appFaviconLink');
    if (iconLink) iconLink.setAttribute('href', dataUrl);
    if (faviconLink) faviconLink.setAttribute('href', dataUrl);
  }
  setupAppIcon();

  // ---------- Configuracao de WiFi sem editar codigo ----------
  // Roda ANTES de qualquer coisa que dependa do Three.js. O Arduino, quando
  // esta em modo de configuracao (hotspot proprio), nao tem internet
  // nenhuma -- entao os <script src="https://..."> do Three.js/OrbitControls
  // nunca carregam, e se o resto do app tentasse rodar mesmo assim ele
  // travaria bem no comeco (THREE undefined), deixando a tela de WiFi
  // sem reacao nenhuma aos toques. Por isso essa parte funciona sozinha,
  // sem tocar em nada 3D, e so chama initMainApp() (definido mais abaixo,
  // com todo o resto do app) quando NAO estiver em modo de configuracao.
  // So mostra um linkzinho discreto "Configurar rede WiFi" -- o formulario
  // em si (SSID/senha) fica escondido ate o usuario tocar nele, pra manter
  // a tela inicial limpa mesmo quando o Arduino esta sem WiFi configurado.
  function showWifiSetupUI() {
    document.getElementById('wifiSetupToggle').classList.remove('hidden');
  }
  document.getElementById('wifiSetupToggle').addEventListener('click', function () {
    this.classList.add('hidden');
    document.getElementById('wifiSetupSection').classList.remove('hidden');
  });

  document.getElementById('wifiScanBtn').addEventListener('click', function () {
    var results = document.getElementById('wifiScanResults');
    results.textContent = 'Procurando...';
    fetch('/wifiScan').then(function (r) { return r.json(); }).then(function (d) {
      results.innerHTML = '';
      var networks = d.networks || [];
      if (!networks.length) {
        results.textContent = 'Nenhuma rede encontrada por aqui -- digite o nome manualmente acima.';
        return;
      }
      networks.forEach(function (name) {
        var btn = document.createElement('button');
        btn.className = 'secondary';
        btn.style.width = '100%';
        btn.style.marginBottom = '6px';
        btn.textContent = name;
        btn.addEventListener('click', function () {
          document.getElementById('wifiSsidInput').value = name;
        });
        results.appendChild(btn);
      });
    }).catch(function () {
      results.textContent = 'Nao foi possivel procurar redes -- digite o nome manualmente acima.';
    });
  });

  document.getElementById('wifiSaveBtn').addEventListener('click', function () {
    var ssid = document.getElementById('wifiSsidInput').value.trim();
    var pass = document.getElementById('wifiPassInput').value;
    var msg = document.getElementById('wifiSetupMsg');
    if (!ssid) { msg.textContent = 'Digite o nome da rede.'; return; }
    msg.textContent = 'Conectando...';
    fetch('/wifiSave?ssid=' + encodeURIComponent(ssid) + '&pass=' + encodeURIComponent(pass))
      .then(function () {
        msg.textContent = 'Configurado! O Arduino vai reiniciar. Conecte seu celular na rede "' + ssid + '" e reabra este app (o endereco pode mudar -- confira no Serial Monitor se precisar).';
      }).catch(function () {
        msg.textContent = 'O Arduino esta reiniciando com a nova configuracao...';
      });
  });

  fetch('/wifiStatus').then(function (r) { return r.json(); }).then(function (d) {
    if (d.setupMode) {
      showWifiSetupUI();
    } else {
      initMainApp();
    }
  }).catch(function () {
    // se nem /wifiStatus respondeu, tenta seguir com o app normal mesmo assim
    initMainApp();
  });

  // ---------- Resto do app (3D, painel, menu, configuracoes...) -- so roda
  // fora do modo de configuracao de WiFi, onde o Three.js consegue carregar ----------
  function initMainApp() {

  var MAX_SLOTS = 6;
  var ALLOWED_PINS = [3, 5, 6, 9, 10, 11];
  var SPACING = 34;

  var serverAngles = new Array(MAX_SLOTS).fill(0);
  var selectedConfigId = null;
  var panelOpen = false;

  // ---------- Persistencia local das configuracoes ----------
  function loadConfigs() {
    try {
      var raw = localStorage.getItem('servoConfigs');
      if (raw) return JSON.parse(raw);
    } catch (e) {}
    return [];
  }
  function saveConfigs() {
    try { localStorage.setItem('servoConfigs', JSON.stringify(servoConfigs)); } catch (e) {}
  }
  var servoConfigs = loadConfigs();
  var nextConfigId = 1;
  servoConfigs.forEach(function (c) {
    var n = parseInt(c.id, 10);
    if (!isNaN(n) && n >= nextConfigId) nextConfigId = n + 1;
  });

  function hexColor(intVal) {
    var s = intVal.toString(16);
    while (s.length < 6) s = '0' + s;
    return '#' + s;
  }

  // Liga um <input type=range> a um <span> que mostra o valor atual; tocar
  // no numero abre um campinho pra digitar um valor exato, sem perder o
  // slider. Ao confirmar, dispara 'input'+'change' no slider normalmente,
  // entao qualquer listener ja existente continua funcionando igual.
  function bindEditableValue(sliderEl, valEl) {
    valEl.classList.add('editable-val');
    valEl.addEventListener('click', function (e) {
      e.stopPropagation();
      if (valEl.nextSibling && valEl.nextSibling.classList && valEl.nextSibling.classList.contains('inline-value-input')) return;
      var input = document.createElement('input');
      input.type = 'number';
      input.className = 'inline-value-input';
      input.value = sliderEl.value;
      if (sliderEl.min !== '') input.min = sliderEl.min;
      if (sliderEl.max !== '') input.max = sliderEl.max;
      input.step = sliderEl.step || 1;
      valEl.style.display = 'none';
      valEl.insertAdjacentElement('afterend', input);
      input.focus();
      input.select();

      function commit() {
        var v = parseFloat(input.value);
        if (isNaN(v)) v = parseFloat(sliderEl.value);
        if (sliderEl.min !== '') v = Math.max(parseFloat(sliderEl.min), v);
        if (sliderEl.max !== '') v = Math.min(parseFloat(sliderEl.max), v);
        sliderEl.value = v;
        if (input.parentNode) input.parentNode.removeChild(input);
        valEl.style.display = '';
        sliderEl.dispatchEvent(new Event('input', { bubbles: true }));
        sliderEl.dispatchEvent(new Event('change', { bubbles: true }));
      }
      input.addEventListener('blur', commit);
      input.addEventListener('keydown', function (ev) {
        if (ev.key === 'Enter') input.blur();
      });
    });
  }

  function pushConfigToArduino(cfg) {
    var slot = cfg.position - 1;
    var min = cfg.minAngle !== undefined ? cfg.minAngle : 0;
    var max = cfg.maxAngle !== undefined ? cfg.maxAngle : 180;
    fetch('/configure?slot=' + slot + '&pin=' + cfg.pin + '&min=' + min + '&max=' + max).catch(function () {});
  }

  function pushServosToArduino() {
    fetch('/servos', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(servoConfigs)
    }).catch(function () {});
  }

  // A memoria do Arduino manda: ao abrir a pagina, busca a config salva la
  // (nao a do Safari) e usa ela. So cai para o cache local se o Arduino nao
  // responder (ex: testando a interface sem a placa).
  function initServoConfigsFromArduino() {
    fetch('/servos').then(function (r) { return r.json(); }).then(function (data) {
      if (Array.isArray(data)) {
        servoConfigs = data;
        nextConfigId = 1;
        servoConfigs.forEach(function (c) {
          var n = parseInt(c.id, 10);
          if (!isNaN(n) && n >= nextConfigId) nextConfigId = n + 1;
        });
        saveConfigs();
      }
      servoConfigs.forEach(function (cfg) { pushConfigToArduino(cfg); });
      rebuildScene();
      updatePanelPathSection();
    }).catch(function () {
      servoConfigs.forEach(function (cfg) { pushConfigToArduino(cfg); });
      rebuildScene();
    });
  }

  // ---------- Three.js scene ----------
  var container = document.getElementById('scene-container');
  var scene = new THREE.Scene();
  scene.background = new THREE.Color(0x0e1116);
  scene.fog = new THREE.Fog(0x0e1116, 200, 480);

  var camera = new THREE.PerspectiveCamera(55, 1, 0.1, 2000);
  camera.position.set(0, 50, 220);

  var renderer = new THREE.WebGLRenderer({ antialias: true });
  renderer.setPixelRatio(window.devicePixelRatio || 1);
  container.appendChild(renderer.domElement);

  scene.add(new THREE.AmbientLight(0xffffff, 0.6));
  var dLight = new THREE.DirectionalLight(0xffffff, 0.9);
  dLight.position.set(80, 140, 80);
  scene.add(dLight);
  var dLight2 = new THREE.DirectionalLight(0x88aaff, 0.25);
  dLight2.position.set(-90, 50, -70);
  scene.add(dLight2);

  var controls = new THREE.OrbitControls(camera, renderer.domElement);
  controls.enableDamping = true;
  controls.dampingFactor = 0.08;
  controls.enablePan = true;
  controls.screenSpacePanning = true;
  controls.minDistance = 5;
  controls.maxDistance = 1000;
  controls.maxPolarAngle = Math.PI;
  controls.target.set(0, 15, 0);
  controls.update();

  // chao
  var floorMat = new THREE.MeshStandardMaterial({ color: 0x161b24, roughness: 0.95, metalness: 0 });
  var floor = new THREE.Mesh(new THREE.PlaneGeometry(260, 160), floorMat);
  floor.rotation.x = -Math.PI / 2;
  scene.add(floor);
  var grid = new THREE.GridHelper(260, 26, 0x2a3140, 0x1c222c);
  grid.position.y = 0.05;
  scene.add(grid);

  var selectionRing = new THREE.Mesh(
    new THREE.RingGeometry(15, 18, 32),
    new THREE.MeshBasicMaterial({ color: 0xffffff, side: THREE.DoubleSide, transparent: true, opacity: 0.85 })
  );
  selectionRing.rotation.x = -Math.PI / 2;
  selectionRing.position.y = 0.08;
  selectionRing.visible = false;
  scene.add(selectionRing);

  // ---------- Modelo estilo micro servo MG90 ----------
  function buildMg90(caseColor) {
    var group = new THREE.Group();

    var caseMat = new THREE.MeshStandardMaterial({ color: caseColor, roughness: 0.55, metalness: 0.1 });
    var darkMat = new THREE.MeshStandardMaterial({ color: 0x14181f, roughness: 0.6, metalness: 0.1 });
    var hornMat = new THREE.MeshStandardMaterial({ color: 0xf2f2f2, roughness: 0.4, metalness: 0.05 });
    var shaftMat = new THREE.MeshStandardMaterial({ color: 0x2b2f36, roughness: 0.4, metalness: 0.3 });

    var body = new THREE.Mesh(new THREE.BoxGeometry(23, 22, 12), caseMat);
    body.position.y = 11;
    group.add(body);

    var topCover = new THREE.Mesh(new THREE.BoxGeometry(23.2, 4, 12.2), darkMat);
    topCover.position.y = 24;
    group.add(topCover);

    var bottomCover = new THREE.Mesh(new THREE.BoxGeometry(23.2, 2.5, 12.2), darkMat);
    bottomCover.position.y = 1.25;
    group.add(bottomCover);

    var tabGeo = new THREE.BoxGeometry(8, 2, 12.2);
    var tabL = new THREE.Mesh(tabGeo, darkMat);
    tabL.position.set(-15.5, 15, 0);
    group.add(tabL);
    var tabR = new THREE.Mesh(tabGeo, darkMat);
    tabR.position.set(15.5, 15, 0);
    group.add(tabR);

    [[-18.5, 15], [18.5, 15]].forEach(function (p) {
      var hole = new THREE.Mesh(new THREE.CylinderGeometry(1, 1, 2.4, 12), new THREE.MeshStandardMaterial({ color: 0x05070a }));
      hole.rotation.x = Math.PI / 2;
      hole.position.set(p[0], p[1], 0);
      group.add(hole);
    });

    var shaft = new THREE.Mesh(new THREE.CylinderGeometry(2.2, 2.2, 5, 20), shaftMat);
    shaft.position.set(-4, 28.5, 0);
    group.add(shaft);

    var hornPivot = new THREE.Group();
    hornPivot.position.set(-4, 30.5, 0);
    group.add(hornPivot);

    var horn = new THREE.Mesh(new THREE.BoxGeometry(24, 2.2, 5), hornMat);
    horn.position.x = 8;
    hornPivot.add(horn);

    var hornCap = new THREE.Mesh(new THREE.CylinderGeometry(3, 3, 2.4, 20), hornMat);
    hornCap.rotation.x = Math.PI / 2;
    hornPivot.add(hornCap);

    [4, 14, 20].forEach(function (x) {
      var hole = new THREE.Mesh(new THREE.CylinderGeometry(0.9, 0.9, 2.4, 10), new THREE.MeshStandardMaterial({ color: 0x111318 }));
      hole.rotation.x = Math.PI / 2;
      hole.position.set(x, 0, 0);
      hornPivot.add(hole);
    });

    var wire = new THREE.Mesh(new THREE.CylinderGeometry(1.1, 1.1, 10, 8), new THREE.MeshStandardMaterial({ color: 0x1a1a1a }));
    wire.position.set(0, 4, 6.5);
    wire.rotation.x = Math.PI / 2.3;
    group.add(wire);

    return { group: group, hornPivot: hornPivot, caseMat: caseMat };
  }

  function makeLabel(text) {
    var canvas = document.createElement('canvas');
    canvas.width = 128; canvas.height = 64;
    var ctx = canvas.getContext('2d');
    ctx.fillStyle = 'rgba(20,24,32,0.85)';
    if (ctx.roundRect) {
      ctx.beginPath();
      ctx.roundRect(4, 12, 120, 40, 10);
      ctx.fill();
    } else {
      ctx.fillRect(4, 12, 120, 40);
    }
    ctx.fillStyle = '#e8ecf1';
    ctx.font = 'bold 24px -apple-system, sans-serif';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(text, 64, 32);
    var tex = new THREE.CanvasTexture(canvas);
    var mat = new THREE.SpriteMaterial({ map: tex, depthTest: false });
    var sprite = new THREE.Sprite(mat);
    sprite.scale.set(18, 9, 1);
    return sprite;
  }

  function slotX(position) {
    return ((position - 1) - (MAX_SLOTS - 1) / 2) * SPACING;
  }

  // ---------- Construcao dinamica da cena a partir das configuracoes ----------
  var sceneModels = {};
  var pickables = [];

  // Sincroniza os modelos 3D com servoConfigs: remove modelos de servos que
  // nao existem mais, atualiza cor/posicao/nome dos que ja existiam, e cria
  // modelo novo pra qualquer servo configurado que ainda nao tinha um.
  // Chamada toda vez que a lista de servos muda (salvar, remover, importar).
  function rebuildScene() {
    var validIds = servoConfigs.map(function (c) { return c.id; });
    Object.keys(sceneModels).forEach(function (id) {
      if (validIds.indexOf(id) === -1) {
        scene.remove(sceneModels[id].group);
        scene.remove(sceneModels[id].label);
        delete sceneModels[id];
      }
    });

    servoConfigs.forEach(function (cfg) {
      var entry = sceneModels[cfg.id];
      if (!entry) {
        var m = buildMg90(cfg.colorHex);
        scene.add(m.group);
        var label = makeLabel(cfg.name || ('Servo ' + cfg.position));
        scene.add(label);
        entry = { group: m.group, hornPivot: m.hornPivot, caseMat: m.caseMat, label: label, displayAngle: 0 };
        sceneModels[cfg.id] = entry;
      } else {
        entry.caseMat.color.setHex(cfg.colorHex);
        scene.remove(entry.label);
        entry.label = makeLabel(cfg.name || ('Servo ' + cfg.position));
        scene.add(entry.label);
      }
      entry.config = cfg;
      var x = slotX(cfg.position);
      entry.group.position.set(x, 0, 0);
      entry.label.position.set(x, 42, 0);
    });

    pickables = [];
    Object.keys(sceneModels).forEach(function (id) {
      sceneModels[id].group.traverse(function (obj) {
        if (obj.isMesh) { obj.userData.configId = id; pickables.push(obj); }
      });
    });

    if (selectedConfigId !== null && !sceneModels[selectedConfigId]) {
      deselectServo();
    }
  }

  function selectServo(id) {
    var entry = sceneModels[id];
    if (!entry) return;
    selectedConfigId = id;
    selectionRing.visible = true;
    selectionRing.material.color.setHex(entry.config.colorHex);
    selectionRing.position.set(entry.group.position.x, 0.08, entry.group.position.z);
    centerCameraOn(entry.group.position);
    if (panelOpen) {
      updatePanelForSelected();
    } else {
      showOpenChip();
    }
  }

  // ---------- Centraliza a camera no servo, mantendo o zoom atual ----------
  var cameraAnim = null;
  function centerCameraOn(pos) {
    var newTarget = new THREE.Vector3(pos.x, 15, pos.z);
    var delta = new THREE.Vector3().subVectors(newTarget, controls.target);
    cameraAnim = {
      startCamPos: camera.position.clone(),
      endCamPos: camera.position.clone().add(delta),
      startTarget: controls.target.clone(),
      endTarget: newTarget,
      startTime: performance.now(),
      duration: 450
    };
  }

  function deselectServo() {
    selectedConfigId = null;
    selectionRing.visible = false;
    hideOpenChip();
    closePanel();
  }

  // ---------- Selecao por toque no modelo ----------
  var raycaster = new THREE.Raycaster();
  var pointerDown = null;

  renderer.domElement.addEventListener('pointerdown', function (e) {
    pointerDown = { x: e.clientX, y: e.clientY, t: Date.now() };
  });
  renderer.domElement.addEventListener('pointerup', function (e) {
    if (!pointerDown) return;
    var dx = e.clientX - pointerDown.x, dy = e.clientY - pointerDown.y;
    var dist = Math.sqrt(dx * dx + dy * dy);
    var dt = Date.now() - pointerDown.t;
    pointerDown = null;
    if (dist > 8 || dt > 500) return;

    var rect = renderer.domElement.getBoundingClientRect();
    var ndc = new THREE.Vector2(
      ((e.clientX - rect.left) / rect.width) * 2 - 1,
      -((e.clientY - rect.top) / rect.height) * 2 + 1
    );
    raycaster.setFromCamera(ndc, camera);
    var hits = raycaster.intersectObjects(pickables, false);
    if (hits.length > 0) {
      selectServo(hits[0].object.userData.configId);
    } else {
      deselectServo();
    }
  });

  // ---------- Pagina inicial ----------
  var homePage = document.getElementById('homePage');
  var isConnected = true;

  function showHomePage() {
    homePage.classList.remove('hidden');
  }
  function hideHomePage() {
    homePage.classList.add('hidden');
  }
  document.getElementById('startSimBtn').addEventListener('click', function () {
    hideHomePage();
    isConnected = true;
    updatePollingState();
  });

  document.getElementById('menuWifiSetupBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
    if (!confirm('Isso apaga a rede WiFi salva e reinicia o Arduino em modo de configuracao. Continuar?')) return;
    fetch('/wifiReset').catch(function () {});
    alert('Reiniciando em modo de configuracao. Conecte-se a rede "ServoController-Setup" e abra o mesmo endereco de novo.');
  });

  // ---------- Menu (tela cheia) ----------
  var menuBtn = document.getElementById('menuBtn');
  var menuOverlay = document.getElementById('menuOverlay');
  menuBtn.addEventListener('click', function () {
    menuOverlay.classList.remove('hidden');
  });
  document.getElementById('menuBackBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
  });
  document.getElementById('menuConfigBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
    openConfigOverlay();
  });
  document.getElementById('menuExitBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
    deselectServo();
    isConnected = false;
    updatePollingState();
    showHomePage();
  });

  // ---------- Modo simulacao (servos nao se movem de verdade, so no 3D) ----------
  var simulationMode = false;
  var simAngle = new Array(MAX_SLOTS).fill(0);
  var simTarget = new Array(MAX_SLOTS).fill(0);
  var simSpeed = new Array(MAX_SLOTS).fill(60);

  function currentAngleOf(slot) {
    return simulationMode ? simAngle[slot] : serverAngles[slot];
  }

  function updateSimAngles(dtSec) {
    for (var i = 0; i < MAX_SLOTS; i++) {
      if (simAngle[i] !== simTarget[i]) {
        var diff = simTarget[i] - simAngle[i];
        var maxStep = simSpeed[i] * dtSec;
        if (Math.abs(diff) <= maxStep) simAngle[i] = simTarget[i];
        else simAngle[i] += (diff > 0 ? maxStep : -maxStep);
      }
    }
  }

  document.getElementById('menuSimBtn').addEventListener('click', function () {
    simulationMode = !simulationMode;
    if (simulationMode) {
      for (var i = 0; i < MAX_SLOTS; i++) { simAngle[i] = serverAngles[i]; simTarget[i] = serverAngles[i]; }
    }
    document.getElementById('simStateLabel').textContent = simulationMode ? 'Ligado' : 'Desligado';
    updatePollingState();
    menuOverlay.classList.add('hidden');
  });

  // ---------- Manual ----------
  var manualOverlay = document.getElementById('manualOverlay');
  var GITHUB_REPO_URL = 'https://github.com/alberto403/TrabalhoSD';
  var manualHtml =
    '<a class="manual-github-btn" href="' + GITHUB_REPO_URL + '" target="_blank" rel="noopener">' +
    '<svg width="18" height="18" viewBox="0 0 24 24" fill="currentColor"><path d="M12 .3a12 12 0 0 0-3.8 23.4c.6.1.8-.3.8-.6v-2.2c-3.3.7-4-1.6-4-1.6-.6-1.4-1.4-1.8-1.4-1.8-1.1-.8.1-.8.1-.8 1.2.1 1.9 1.3 1.9 1.3 1.1 1.9 2.9 1.3 3.6 1 .1-.8.4-1.3.8-1.6-2.7-.3-5.5-1.3-5.5-6 0-1.3.5-2.4 1.3-3.2-.1-.3-.6-1.6.1-3.3 0 0 1-.3 3.3 1.2a11.5 11.5 0 0 1 6 0c2.3-1.5 3.3-1.2 3.3-1.2.7 1.7.2 3 .1 3.3.8.8 1.3 1.9 1.3 3.2 0 4.7-2.8 5.7-5.5 6 .4.4.8 1.1.8 2.2v3.3c0 .3.2.7.8.6A12 12 0 0 0 12 .3z"/></svg>' +
    '<span>Ver codigo no GitHub</span></a>' +
    '<div class="manual-section"><h3>Pagina inicial</h3><p>Ao abrir o app, toque em "Iniciar simulacao" para carregar a cena 3D e comecar a usar. O botao "Sair" no menu volta pra essa tela e desliga o monitoramento (poupa dados/bateria).</p></div>' +
    '<div class="manual-section"><h3>Simulacao 3D</h3><p>Cada servo configurado aparece como um modelo em fileira. Toque num servo pra seleciona-lo (abre um chip no canto pra abrir os controles). Arraste com o dedo pra girar a camera, use dois dedos pra dar zoom/pan.</p></div>' +
    '<div class="manual-section"><h3>Controles do servo</h3><p>No painel do servo: arraste o slider "Posicao atual" pra mover na hora; use "Mover para (absoluto)" pra ir direto a um angulo; "Mover relativo" soma/subtrai graus da posicao atual; "Posicao inicial" volta o servo pra 0 graus; a "Velocidade" controla a rampa usada pelos botoes e pelos caminhos.</p></div>' +
    '<div class="manual-section"><h3>Configurar servos (menu)</h3><p>Cadastre ate 6 servos: nome, pino PWM (3, 5, 6, 9, 10 ou 11), posicao no espaco 3D (1 a 6), uma cor (toque no campo de cor pra abrir a paleta com quadrados rapidos, barra de matiz e o quadrado de tom/saturacao) e os angulos minimo/maximo de curso (protege servos com curso mecanico menor que 0-180).</p></div>' +
    '<div class="manual-section"><h3>Todos os campos numericos</h3><p>Em qualquer slider da interface, toque no numero (sublinhado) ao lado do rotulo pra abrir um campinho e digitar um valor exato, em vez de arrastar.</p></div>' +
    '<div class="manual-section"><h3>Configurar caminho (menu)</h3><p>Um caminho e uma sequencia de posicoes e pausas reutilizavel por qualquer servo. Adicione passos de "Posicao" (absoluto/relativo + velocidade -- ou toque "Capturar posicao atual" pra usar a posicao do servo selecionado na simulacao) ou "Pausa" (espera em ms), reordene com as setas. Depois, escolha esse caminho no painel do servo (campo "Caminho") pra poder dar play com repeticao (nenhuma, repetir, ida-e-volta) e numero de repeticoes ou infinito.</p></div>' +
    '<div class="manual-section"><h3>Configurar execucao de caminhos (menu)</h3><p>Monta uma sequencia PROPRIA de cada servo, combinando varios caminhos e delays em ordem (ex: delay, caminho 1, delay, caminho 2, repetir). O botao de play no canto superior direito da simulacao 3D dispara a execucao configurada de todos os servos ao mesmo tempo.</p></div>' +
    '<div class="manual-section"><h3>Abrir arquivo (menu)</h3><p>Mostra o conteudo bruto (JSON) dos arquivos de servos e caminhos gravados na memoria do Arduino -- util pra conferir se algo foi salvo corretamente.</p></div>' +
    '<div class="manual-section"><h3>Exportar / Importar configuracao (menu)</h3><p>Exportar baixa um arquivo .json com todos os servos e caminhos, pra guardar de backup. Importar le esse arquivo de volta e substitui a configuracao atual -- confirme antes de importar, pois nao tem como desfazer.</p></div>' +
    '<div class="manual-section"><h3>Reconfigurar WiFi (menu)</h3><p>Apaga a rede WiFi salva e reinicia o Arduino em modo de configuracao: ele cria a rede "ServoController-Setup" (senha config1234). Conecte-se nela, abra o endereco mostrado, escolha a rede de verdade e digite a senha -- sem precisar recompilar nada.</p></div>' +
    '<div class="manual-section"><h3>Modo simulacao (menu)</h3><p>Quando ligado, os comandos movem o modelo 3D sem mexer nos servos de verdade -- util pra testar a interface sem hardware conectado ou sem energizar os servos.</p></div>';

  document.getElementById('menuManualBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
    document.getElementById('manualBody').innerHTML = manualHtml;
    manualOverlay.classList.remove('hidden');
  });
  document.getElementById('manualBackBtn').addEventListener('click', function () {
    manualOverlay.classList.add('hidden');
  });

  // ---------- Exportar / importar configuracao (backup em arquivo) ----------
  document.getElementById('menuExportBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
    var backup = { servoConfigs: servoConfigs, paths: paths, exportedAt: new Date().toISOString() };
    var blob = new Blob([JSON.stringify(backup, null, 2)], { type: 'application/json' });
    var url = URL.createObjectURL(blob);
    var a = document.createElement('a');
    a.href = url;
    a.download = 'servo-controller-backup.json';
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    setTimeout(function () { URL.revokeObjectURL(url); }, 2000);
  });

  var importFileInput = document.getElementById('importFileInput');
  document.getElementById('menuImportBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
    importFileInput.value = '';
    importFileInput.click();
  });
  importFileInput.addEventListener('change', function () {
    var file = importFileInput.files[0];
    if (!file) return;
    var reader = new FileReader();
    reader.onload = function () {
      var data;
      try { data = JSON.parse(reader.result); } catch (e) { alert('Arquivo invalido.'); return; }
      if (!data || !Array.isArray(data.servoConfigs) || !Array.isArray(data.paths)) {
        alert('Arquivo nao parece ser um backup valido.');
        return;
      }
      if (!confirm('Importar esse backup vai substituir a configuracao atual de servos e caminhos. Continuar?')) return;

      servoConfigs = data.servoConfigs;
      nextConfigId = 1;
      servoConfigs.forEach(function (c) {
        var n = parseInt(c.id, 10);
        if (!isNaN(n) && n >= nextConfigId) nextConfigId = n + 1;
      });
      paths = data.paths;
      nextPathId = 1;
      paths.forEach(function (p) {
        var n = parseInt(p.id, 10);
        if (!isNaN(n) && n >= nextPathId) nextPathId = n + 1;
      });

      saveConfigs();
      savePathsLocal();
      servoConfigs.forEach(function (cfg) { pushConfigToArduino(cfg); });
      pushServosToArduino();
      pushPathsToArduino();
      rebuildScene();
      deselectServo();
      alert('Backup importado com sucesso.');
    };
    reader.readAsText(file);
  });

  // ---------- Chip "abrir interface" ----------
  var openChip = document.getElementById('openChip');
  var openChipDot = document.getElementById('openChipDot');
  var openChipLabel = document.getElementById('openChipLabel');

  function showOpenChip() {
    var cfg = sceneModels[selectedConfigId].config;
    openChipDot.style.background = hexColor(cfg.colorHex);
    openChipLabel.textContent = 'Abrir ' + (cfg.name || ('Servo ' + cfg.position));
    openChip.classList.remove('hidden');
  }
  function hideOpenChip() {
    openChip.classList.add('hidden');
  }
  openChip.addEventListener('click', openPanel);

  // ---------- Painel de controle ----------
  var panel = document.getElementById('panel');
  var panelTitle = document.getElementById('panelTitle');

  function openPanel() {
    if (selectedConfigId === null) return;
    panelOpen = true;
    hideOpenChip();
    updatePanelForSelected();
    panel.classList.remove('hidden');
  }
  function closePanel() {
    panelOpen = false;
    panel.classList.add('hidden');
    if (selectedConfigId !== null) showOpenChip();
  }
  function updatePanelForSelected() {
    var entry = sceneModels[selectedConfigId];
    var cfg = entry.config;
    panelTitle.textContent = cfg.name || ('Servo ' + cfg.position);
    panel.style.borderColor = hexColor(cfg.colorHex);

    var minA = cfg.minAngle !== undefined ? cfg.minAngle : 0;
    var maxA = cfg.maxAngle !== undefined ? cfg.maxAngle : 180;
    document.getElementById('absInput').min = minA;
    document.getElementById('absInput').max = maxA;
    document.getElementById('posSlider').min = minA;
    document.getElementById('posSlider').max = maxA;

    var curAngle = Math.round(currentAngleOf(cfg.position - 1));
    document.getElementById('absInput').value = curAngle;
    document.getElementById('absVal').textContent = curAngle;
    document.getElementById('posSlider').value = curAngle;
    document.getElementById('posSliderReadout').textContent = curAngle;
    updatePanelPathSection();
  }
  document.getElementById('hidePanelBtn').addEventListener('click', closePanel);

  // ---------- Zoom da camera no servo selecionado ----------
  document.getElementById('focusBtn').addEventListener('click', function () {
    if (selectedConfigId === null) return;
    var pos = sceneModels[selectedConfigId].group.position;
    cameraAnim = {
      startCamPos: camera.position.clone(),
      endCamPos: new THREE.Vector3(pos.x + 30, 42, pos.z + 68),
      startTarget: controls.target.clone(),
      endTarget: new THREE.Vector3(pos.x, 15, pos.z),
      startTime: performance.now(),
      duration: 550
    };
  });

  function angleToRadians(angle) {
    return THREE.MathUtils.degToRad(angle - 90);
  }

  function resize() {
    var w = container.clientWidth, h = container.clientHeight;
    camera.aspect = w / h;
    camera.updateProjectionMatrix();
    renderer.setSize(w, h);
  }
  window.addEventListener('resize', resize);
  window.addEventListener('orientationchange', function () { setTimeout(resize, 200); });
  resize();

  var lastFrameTime = performance.now();
  function animate() {
    requestAnimationFrame(animate);
    var now = performance.now();
    var dt = (now - lastFrameTime) / 1000;
    lastFrameTime = now;
    if (simulationMode) updateSimAngles(dt);

    Object.keys(sceneModels).forEach(function (id) {
      var entry = sceneModels[id];
      var slot = entry.config.position - 1;
      var target = currentAngleOf(slot);
      entry.displayAngle += (target - entry.displayAngle) * 0.15;
      entry.hornPivot.rotation.y = angleToRadians(entry.displayAngle);
    });

    if (panelOpen && selectedConfigId !== null && sceneModels[selectedConfigId] &&
        (performance.now() - lastPosInteraction > 400)) {
      var selSlot = sceneModels[selectedConfigId].config.position - 1;
      var curAngle = Math.round(currentAngleOf(selSlot));
      posSlider.value = curAngle;
      posSliderReadout.textContent = curAngle;
    }

    if (cameraAnim) {
      var elapsed = performance.now() - cameraAnim.startTime;
      var t = Math.min(elapsed / cameraAnim.duration, 1);
      var ease = t * (2 - t);
      camera.position.lerpVectors(cameraAnim.startCamPos, cameraAnim.endCamPos, ease);
      controls.target.lerpVectors(cameraAnim.startTarget, cameraAnim.endTarget, ease);
      if (t >= 1) cameraAnim = null;
    }

    controls.update();
    renderer.render(scene, camera);
  }
  animate();

  // ---------- Comunicacao com o Arduino ----------
  var playingSlots = new Array(MAX_SLOTS).fill(false);
  function poll() {
    fetch('/status').then(function (r) { return r.json(); }).then(function (d) {
      serverAngles = d.s;
      if (Array.isArray(d.p)) playingSlots = d.p;
      if (panelOpen) updatePlayIcon();
    }).catch(function () {});
  }
  var pollTimer = null;
  function startPolling() {
    if (pollTimer) return;
    poll();
    pollTimer = setInterval(poll, 150);
  }
  function stopPolling() {
    if (pollTimer) { clearInterval(pollTimer); pollTimer = null; }
  }
  var isConnected = true;
  function updatePollingState() {
    if (isConnected && !simulationMode) startPolling(); else stopPolling();
  }
  updatePollingState();

  // ---------- Fila global de requisicoes /move para o hardware real ----------
  // O Arduino so processa uma conexao HTTP por vez (o radio WiFi tem uma
  // latencia real por requisicao). Se varios servos tocam execucoes ao
  // mesmo tempo (ou o slider arrasta enquanto algo toca), disparar fetch()
  // concorrentes faz elas chegarem fora de ordem no Arduino -- exatamente
  // o efeito de movimento aleatorio/dessincronizado. Por isso toda
  // requisicao de movimento real passa por aqui: uma de cada vez.
  var moveQueue = [];
  var moveBusy = false;

  function enqueueMove(url) {
    moveQueue.push(url);
    drainMoveQueue();
  }

  function drainMoveQueue() {
    if (moveBusy || moveQueue.length === 0) return;
    moveBusy = true;
    var url = moveQueue.shift();
    fetch(url).catch(function () {}).then(function () {
      moveBusy = false;
      trySendPosSlider();
      drainMoveQueue();
    });
  }

  function sendMoveDirect(slot, mode, value, speed, snap) {
    if (simulationMode) {
      var cur = simAngle[slot];
      var target = mode === 'abs' ? value : cur + value;
      target = Math.max(0, Math.min(180, target));
      simTarget[slot] = target;
      simSpeed[slot] = speed;
      if (snap) simAngle[slot] = target;
    } else {
      var url = '/move?id=' + slot + '&mode=' + mode + '&val=' + value + '&spd=' + speed;
      if (snap) url += '&snap=1';
      enqueueMove(url);
    }
  }

  function sendMove(mode, val, snap) {
    if (selectedConfigId === null) return;
    var slot = sceneModels[selectedConfigId].config.position - 1;
    var spd = parseFloat(document.getElementById('spdInput').value);
    sendMoveDirect(slot, mode, parseFloat(val), spd, snap);
  }

  var absInput = document.getElementById('absInput');
  var absVal = document.getElementById('absVal');
  absInput.addEventListener('input', function () { absVal.textContent = absInput.value; });
  bindEditableValue(absInput, absVal);

  var relInput = document.getElementById('relInput');
  var relVal = document.getElementById('relVal');
  relInput.addEventListener('input', function () { relVal.textContent = relInput.value; });
  bindEditableValue(relInput, relVal);

  document.getElementById('absBtn').addEventListener('click', function () {
    sendMove('abs', document.getElementById('absInput').value);
  });
  document.getElementById('relBtn').addEventListener('click', function () {
    sendMove('rel', document.getElementById('relInput').value);
  });
  document.getElementById('homePosBtn').addEventListener('click', function () {
    sendMove('abs', 0);
  });

  var panelRepeatCountInput = document.getElementById('panelRepeatCount');
  var panelRepeatCountVal = document.getElementById('panelRepeatCountVal');
  panelRepeatCountInput.addEventListener('input', function () {
    panelRepeatCountVal.textContent = panelRepeatCountInput.value;
  });
  bindEditableValue(panelRepeatCountInput, panelRepeatCountVal);

  var spdInput = document.getElementById('spdInput');
  var spdVal = document.getElementById('spdVal');
  spdInput.addEventListener('input', function () {
    spdVal.textContent = spdInput.value;
  });
  bindEditableValue(spdInput, spdVal);

  // ---------- Slider de posicao (com display da posicao atual ao lado) ----------
  // Em vez de rastrear pointerdown/pointerup (que podem ser cancelados no
  // meio do gesto em iOS dentro de um painel com rolagem, fazendo o loop de
  // animacao brigar com o proprio dedo), guardamos so "quando foi a ultima
  // vez que o usuario mexeu no slider" e usamos isso pra decidir se e
  // seguro sobrescrever o valor com a posicao do servidor.
  var posSlider = document.getElementById('posSlider');
  var posSliderReadout = document.getElementById('posSliderReadout');
  var lastPosInteraction = -9999;

  // No hardware real, o Arduino processa uma conexao HTTP por vez e cada
  // uma tem uma latencia real (radio WiFi + logica bloqueante no loop()).
  // Se a gente disparar uma requisicao a cada evento de arrasto, elas se
  // acumulam e podem chegar fora de ordem -- daria exatamente esse efeito
  // de atraso/posicao errada. Em vez de um intervalo fixo (que ou fica
  // lento demais ou rapido demais dependendo da rede), so mandamos a
  // PROXIMA requisicao depois que a anterior respondeu, sempre com o valor
  // mais recente do slider (descartando os intermediarios).
  var posSliderPendingValue = null;

  function sendPosSliderReal(val) {
    if (selectedConfigId === null) return;
    posSliderPendingValue = val;
    trySendPosSlider();
  }

  function trySendPosSlider() {
    if (moveBusy || posSliderPendingValue === null || selectedConfigId === null) return;
    var val = posSliderPendingValue;
    posSliderPendingValue = null;
    var slot = sceneModels[selectedConfigId].config.position - 1;
    var spd = parseFloat(document.getElementById('spdInput').value);
    var url = '/move?id=' + slot + '&mode=abs&val=' + val + '&spd=' + spd + '&snap=1';
    moveBusy = true;
    fetch(url).catch(function () {}).then(function () {
      moveBusy = false;
      trySendPosSlider();
      drainMoveQueue();
    });
  }

  function onPosSliderMove() {
    lastPosInteraction = performance.now();
    posSliderReadout.textContent = posSlider.value;
    if (simulationMode) {
      // local, sem rede: pode responder a cada evento sem custo nenhum.
      sendMove('abs', posSlider.value, true);
    } else {
      sendPosSliderReal(posSlider.value);
    }
  }
  posSlider.addEventListener('input', onPosSliderMove);
  posSlider.addEventListener('change', onPosSliderMove);
  bindEditableValue(posSlider, posSliderReadout);

  // ---------- Tela de configuracao de servos ----------
  var configOverlay = document.getElementById('configOverlay');
  var slotListView = document.getElementById('slotListView');
  var slotEditView = document.getElementById('slotEditView');
  var configTitle = document.getElementById('configTitle');
  var configBackBtn = document.getElementById('configBackBtn');
  var configCloseBtn = document.getElementById('configCloseBtn');
  var editingId = null;

  function openConfigOverlay() {
    showSlotList();
    configOverlay.classList.remove('hidden');
  }
  function closeConfigOverlay() {
    configOverlay.classList.add('hidden');
  }
  configCloseBtn.addEventListener('click', closeConfigOverlay);
  configBackBtn.addEventListener('click', showSlotList);

  function showSlotList() {
    editingId = null;
    configTitle.textContent = 'Configurar servos';
    configBackBtn.classList.add('hidden');
    slotEditView.classList.add('hidden');
    slotListView.classList.remove('hidden');
    renderSlotList();
  }

  function renderSlotList() {
    slotListView.innerHTML = '';
    servoConfigs.slice().sort(function (a, b) { return a.position - b.position; }).forEach(function (cfg) {
      var row = document.createElement('div');
      row.className = 'slot-row';

      var swatch = document.createElement('div');
      swatch.className = 'slot-swatch';
      swatch.style.background = hexColor(cfg.colorHex);

      var info = document.createElement('div');
      info.className = 'slot-info';
      var name = document.createElement('div');
      name.className = 'slot-name';
      name.textContent = cfg.name || ('Servo ' + cfg.position);
      var sub = document.createElement('div');
      sub.className = 'slot-sub';
      sub.textContent = 'Posicao ' + cfg.position + ' - Pino ' + cfg.pin;
      info.appendChild(name);
      info.appendChild(sub);

      var delBtn = document.createElement('button');
      delBtn.className = 'mini-icon-btn';
      delBtn.textContent = '✕';
      delBtn.title = 'Remover';
      delBtn.addEventListener('click', function (e) {
        e.stopPropagation();
        deleteServoConfig(cfg.id);
      });

      row.appendChild(swatch);
      row.appendChild(info);
      row.appendChild(delBtn);
      row.addEventListener('click', function () { showSlotEdit(cfg.id); });
      slotListView.appendChild(row);
    });

    var addBtn = document.createElement('button');
    addBtn.id = 'addServoBtn';
    addBtn.textContent = '+ Adicionar servo';
    if (servoConfigs.length >= MAX_SLOTS) addBtn.classList.add('hidden');
    addBtn.addEventListener('click', function () { showSlotEdit(null); });
    slotListView.appendChild(addBtn);
  }

  function showSlotEdit(id) {
    editingId = id;
    var cfg = id ? servoConfigs.filter(function (c) { return c.id === id; })[0] : null;
    configTitle.textContent = cfg ? 'Editar servo' : 'Novo servo';
    configBackBtn.classList.remove('hidden');
    slotListView.classList.add('hidden');
    slotEditView.classList.remove('hidden');

    document.getElementById('cfgName').value = cfg ? cfg.name : '';

    var usedPins = servoConfigs.filter(function (c) { return c.id !== id; }).map(function (c) { return c.pin; });
    var pinSel = document.getElementById('cfgPin');
    pinSel.innerHTML = '';
    ALLOWED_PINS.forEach(function (p) {
      if (usedPins.indexOf(p) !== -1) return;
      var opt = document.createElement('option');
      opt.value = p;
      opt.textContent = 'Pino ' + p;
      pinSel.appendChild(opt);
    });
    if (cfg) pinSel.value = cfg.pin;

    var usedPositions = servoConfigs.filter(function (c) { return c.id !== id; }).map(function (c) { return c.position; });
    var posSel = document.getElementById('cfgPosition');
    posSel.innerHTML = '';
    for (var p = 1; p <= MAX_SLOTS; p++) {
      if (usedPositions.indexOf(p) !== -1) continue;
      var opt = document.createElement('option');
      opt.value = p;
      opt.textContent = 'Posicao ' + p;
      posSel.appendChild(opt);
    }
    if (cfg) posSel.value = cfg.position;

    setColorFromHex(cfg ? cfg.colorHex : hsvToHex(Math.random() * 360, 0.65, 0.85));
    colorPickerPopup.classList.add('hidden');

    var minAngle = cfg && cfg.minAngle !== undefined ? cfg.minAngle : 0;
    var maxAngle = cfg && cfg.maxAngle !== undefined ? cfg.maxAngle : 180;
    document.getElementById('cfgMinAngle').value = minAngle;
    document.getElementById('cfgMinAngleVal').textContent = minAngle;
    document.getElementById('cfgMaxAngle').value = maxAngle;
    document.getElementById('cfgMaxAngleVal').textContent = maxAngle;

    document.getElementById('cfgRemoveBtn').classList.toggle('hidden', !cfg);
  }

  var cfgMinAngleInput = document.getElementById('cfgMinAngle');
  var cfgMinAngleVal = document.getElementById('cfgMinAngleVal');
  var cfgMaxAngleInput = document.getElementById('cfgMaxAngle');
  var cfgMaxAngleVal = document.getElementById('cfgMaxAngleVal');
  cfgMinAngleInput.addEventListener('input', function () {
    if (parseFloat(cfgMinAngleInput.value) > parseFloat(cfgMaxAngleInput.value)) {
      cfgMaxAngleInput.value = cfgMinAngleInput.value;
      cfgMaxAngleVal.textContent = cfgMaxAngleInput.value;
    }
    cfgMinAngleVal.textContent = cfgMinAngleInput.value;
  });
  cfgMaxAngleInput.addEventListener('input', function () {
    if (parseFloat(cfgMaxAngleInput.value) < parseFloat(cfgMinAngleInput.value)) {
      cfgMinAngleInput.value = cfgMaxAngleInput.value;
      cfgMinAngleVal.textContent = cfgMinAngleInput.value;
    }
    cfgMaxAngleVal.textContent = cfgMaxAngleInput.value;
  });
  bindEditableValue(cfgMinAngleInput, cfgMinAngleVal);
  bindEditableValue(cfgMaxAngleInput, cfgMaxAngleVal);

  document.getElementById('cfgSaveBtn').addEventListener('click', function () {
    var pinSel = document.getElementById('cfgPin');
    var posSel = document.getElementById('cfgPosition');
    if (!pinSel.value || !posSel.value) return;

    var name = document.getElementById('cfgName').value.trim();
    var pin = parseInt(pinSel.value, 10);
    var position = parseInt(posSel.value, 10);
    var colorHex = currentColorHex();
    var minAngle = parseFloat(cfgMinAngleInput.value) || 0;
    var maxAngle = parseFloat(cfgMaxAngleInput.value) || 180;

    var cfg;
    if (editingId) {
      cfg = servoConfigs.filter(function (c) { return c.id === editingId; })[0];
      cfg.name = name; cfg.pin = pin; cfg.position = position; cfg.colorHex = colorHex;
      cfg.minAngle = minAngle; cfg.maxAngle = maxAngle;
    } else {
      cfg = { id: String(nextConfigId++), name: name, pin: pin, position: position, colorHex: colorHex, minAngle: minAngle, maxAngle: maxAngle };
      servoConfigs.push(cfg);
    }
    saveConfigs();
    pushConfigToArduino(cfg);
    pushServosToArduino();
    rebuildScene();
    showSlotList();
  });

  function deleteServoConfig(id) {
    var cfg = servoConfigs.filter(function (c) { return c.id === id; })[0];
    if (!cfg) return;
    if (!confirm('Remover "' + (cfg.name || ('Servo ' + cfg.position)) + '"?')) return;
    servoConfigs = servoConfigs.filter(function (c) { return c.id !== id; });
    saveConfigs();
    pushServosToArduino();
    rebuildScene();
    showSlotList();
  }

  document.getElementById('cfgRemoveBtn').addEventListener('click', function () {
    if (!editingId) return;
    deleteServoConfig(editingId);
  });

  // ---------- Seletor de cor (quadrado saturacao/tom + barra de matiz + swatches) ----------
  var QUICK_COLORS = [
    { name: 'Preto', hex: 0x000000 },
    { name: 'Branco', hex: 0xffffff },
    { name: 'Cinza', hex: 0x757575 },
    { name: 'Vermelho', hex: 0xe53935 },
    { name: 'Laranja', hex: 0xfb8c00 },
    { name: 'Amarelo', hex: 0xfdd835 },
    { name: 'Verde', hex: 0x43a047 },
    { name: 'Azul', hex: 0x1e88e5 },
    { name: 'Roxo', hex: 0x8e24aa },
    { name: 'Rosa', hex: 0xd81b60 }
  ];

  // Converte matiz/saturacao/valor (h: 0-360, s e v: 0-1) pra um inteiro
  // 0xRRGGBB -- e o mesmo formato usado em colorHex nos servos. Formula
  // padrao de conversao HSV -> RGB.
  function hsvToHex(h, s, v) {
    var c = v * s;
    var x = c * (1 - Math.abs(((h / 60) % 2) - 1));
    var m = v - c;
    var r, g, b;
    if (h < 60) { r = c; g = x; b = 0; }
    else if (h < 120) { r = x; g = c; b = 0; }
    else if (h < 180) { r = 0; g = c; b = x; }
    else if (h < 240) { r = 0; g = x; b = c; }
    else if (h < 300) { r = x; g = 0; b = c; }
    else { r = c; g = 0; b = x; }
    r = Math.round((r + m) * 255);
    g = Math.round((g + m) * 255);
    b = Math.round((b + m) * 255);
    return (r << 16) | (g << 8) | b;
  }

  // O inverso de hsvToHex() -- usado pra abrir o seletor de cor ja
  // posicionado na cor atual de um servo (em vez de sempre comecar do zero).
  function hexIntToHsv(hex) {
    var r = ((hex >> 16) & 0xff) / 255;
    var g = ((hex >> 8) & 0xff) / 255;
    var b = (hex & 0xff) / 255;
    var max = Math.max(r, g, b), min = Math.min(r, g, b);
    var v = max;
    var d = max - min;
    var s = max === 0 ? 0 : d / max;
    var h = 0;
    if (d !== 0) {
      if (max === r) h = ((g - b) / d) % 6;
      else if (max === g) h = (b - r) / d + 2;
      else h = (r - g) / d + 4;
      h *= 60;
      if (h < 0) h += 360;
    }
    return { h: h, s: s, v: v };
  }

  var colorFieldPreview = document.getElementById('colorFieldPreview');
  var colorPickerPopup = document.getElementById('colorPickerPopup');
  var hueBar = document.getElementById('huebar');
  var hueHandle = document.getElementById('hueHandle');
  var satValSquare = document.getElementById('satValSquare');
  var satValHandle = document.getElementById('satValHandle');

  var currentHue = 210;
  var currentSat = 0.65;
  var currentVal = 0.85;

  function currentColorHex() {
    return hsvToHex(currentHue, currentSat, currentVal);
  }

  function updateColorPreview() {
    var hexStr = hexColor(currentColorHex());
    colorFieldPreview.style.background = hexStr;
    hueHandle.style.left = (currentHue / 360 * 100) + '%';
    hueHandle.style.background = hexColor(hsvToHex(currentHue, 1, 1));
    satValSquare.style.background =
      'linear-gradient(to top, #000, transparent), linear-gradient(to right, #fff, transparent), hsl(' + currentHue + ',100%,50%)';
    satValHandle.style.left = (currentSat * 100) + '%';
    satValHandle.style.top = ((1 - currentVal) * 100) + '%';
    satValHandle.style.background = hexStr;
  }

  function setColorFromHex(hex) {
    var hsv = hexIntToHsv(hex);
    currentHue = hsv.h; currentSat = hsv.s; currentVal = hsv.v;
    updateColorPreview();
  }

  colorFieldPreview.addEventListener('click', function () {
    colorPickerPopup.classList.toggle('hidden');
  });
  document.getElementById('colorPickerDoneBtn').addEventListener('click', function () {
    colorPickerPopup.classList.add('hidden');
  });

  var quickSwatchesEl = document.getElementById('quickSwatches');
  QUICK_COLORS.forEach(function (c) {
    var sw = document.createElement('div');
    sw.className = 'quick-swatch';
    sw.style.background = hexColor(c.hex);
    sw.title = c.name;
    sw.addEventListener('click', function () { setColorFromHex(c.hex); });
    quickSwatchesEl.appendChild(sw);
  });

  function hueFromClientX(clientX) {
    var rect = hueBar.getBoundingClientRect();
    var x = clientX - rect.left;
    var pct = Math.max(0, Math.min(1, x / rect.width));
    return pct * 360;
  }
  var draggingHue = false;
  hueBar.addEventListener('pointerdown', function (e) {
    draggingHue = true;
    currentHue = hueFromClientX(e.clientX);
    updateColorPreview();
  });
  window.addEventListener('pointermove', function (e) {
    if (draggingHue) { currentHue = hueFromClientX(e.clientX); updateColorPreview(); }
  });
  window.addEventListener('pointerup', function () { draggingHue = false; draggingSatVal = false; });

  function satValFromEvent(e) {
    var rect = satValSquare.getBoundingClientRect();
    var x = (e.clientX - rect.left) / rect.width;
    var y = (e.clientY - rect.top) / rect.height;
    return {
      s: Math.max(0, Math.min(1, x)),
      v: Math.max(0, Math.min(1, 1 - y))
    };
  }
  var draggingSatVal = false;
  satValSquare.addEventListener('pointerdown', function (e) {
    draggingSatVal = true;
    var sv = satValFromEvent(e);
    currentSat = sv.s; currentVal = sv.v;
    updateColorPreview();
  });
  window.addEventListener('pointermove', function (e) {
    if (draggingSatVal) {
      var sv = satValFromEvent(e);
      currentSat = sv.s; currentVal = sv.v;
      updateColorPreview();
    }
  });

  updateColorPreview();

  // ---------- Persistencia local dos caminhos (comuns a todos os servos) ----------
  function loadPathsLocal() {
    try {
      var raw = localStorage.getItem('namedPaths');
      if (raw) return JSON.parse(raw);
    } catch (e) {}
    return [];
  }
  function savePathsLocal() {
    try { localStorage.setItem('namedPaths', JSON.stringify(paths)); } catch (e) {}
  }
  var paths = loadPathsLocal();
  var nextPathId = 1;
  paths.forEach(function (p) {
    var n = parseInt(p.id, 10);
    if (!isNaN(n) && n >= nextPathId) nextPathId = n + 1;
  });

  function findPath(id) {
    return paths.filter(function (p) { return p.id === id; })[0] || null;
  }

  function pushPathsToArduino() {
    fetch('/paths', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(paths)
    }).catch(function () {});
  }

  // ---------- Visualizador do conteudo bruto dos arquivos (/servos e /paths) ----------
  function prettyJson(txt) {
    try { return JSON.stringify(JSON.parse(txt), null, 2); } catch (e) { return txt || '(vazio)'; }
  }

  var fileViewOverlay = document.getElementById('fileViewOverlay');
  document.getElementById('fileViewCloseBtn').addEventListener('click', function () {
    fileViewOverlay.classList.add('hidden');
  });

  document.getElementById('menuOpenFileBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
    var servosPre = document.getElementById('fileViewServos');
    var pathsPre = document.getElementById('fileViewPaths');
    servosPre.textContent = 'Carregando...';
    pathsPre.textContent = 'Carregando...';
    fileViewOverlay.classList.remove('hidden');

    fetch('/servos').then(function (r) { return r.text(); }).then(function (txt) {
      servosPre.textContent = prettyJson(txt);
    }).catch(function () { servosPre.textContent = 'Erro ao carregar.'; });

    fetch('/paths').then(function (r) { return r.text(); }).then(function (txt) {
      pathsPre.textContent = prettyJson(txt);
    }).catch(function () { pathsPre.textContent = 'Erro ao carregar.'; });
  });

  // ---------- Editor de caminhos ----------
  var pathOverlay = document.getElementById('pathOverlay');
  var pathListView = document.getElementById('pathListView');
  var pathStepsView = document.getElementById('pathStepsView');
  var stepEditView = document.getElementById('stepEditView');
  var pathTitle = document.getElementById('pathTitle');
  var pathBackBtn = document.getElementById('pathBackBtn');
  var pathCloseBtn = document.getElementById('pathCloseBtn');
  var editingPathId = null;
  var editingStepIndex = null;

  document.getElementById('menuPathBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
    openPathOverlay();
  });

  function openPathOverlay() {
    showPathList();
    pathOverlay.classList.remove('hidden');
  }
  pathCloseBtn.addEventListener('click', function () { pathOverlay.classList.add('hidden'); });
  pathBackBtn.addEventListener('click', function () {
    if (!stepEditView.classList.contains('hidden')) {
      showPathSteps(editingPathId);
    } else {
      showPathList();
    }
  });

  function showPathList() {
    editingPathId = null;
    pathTitle.textContent = 'Configurar caminho';
    pathBackBtn.classList.add('hidden');
    stepEditView.classList.add('hidden');
    pathStepsView.classList.add('hidden');
    pathListView.classList.remove('hidden');

    pathListView.innerHTML = '';
    paths.forEach(function (p) {
      var row = document.createElement('div');
      row.className = 'slot-row';
      var info = document.createElement('div');
      info.className = 'slot-info';
      var name = document.createElement('div');
      name.className = 'slot-name';
      name.textContent = p.name || 'Sem nome';
      var sub = document.createElement('div');
      sub.className = 'slot-sub';
      sub.textContent = p.steps.length + ' passos';
      info.appendChild(name); info.appendChild(sub);

      var delBtn = document.createElement('button');
      delBtn.className = 'mini-icon-btn';
      delBtn.textContent = '✕';
      delBtn.title = 'Remover';
      delBtn.addEventListener('click', function (e) {
        e.stopPropagation();
        deletePath(p.id);
      });

      row.appendChild(info);
      row.appendChild(delBtn);
      row.addEventListener('click', function () { showPathSteps(p.id); });
      pathListView.appendChild(row);
    });

    var addBtn = document.createElement('button');
    addBtn.textContent = '+ Adicionar caminho';
    addBtn.addEventListener('click', function () {
      var p = { id: String(nextPathId++), name: 'Caminho ' + (paths.length + 1), steps: [] };
      paths.push(p);
      showPathSteps(p.id);
    });
    pathListView.appendChild(addBtn);
  }

  function showPathSteps(pathId) {
    editingPathId = pathId;
    var path = findPath(pathId);
    if (!path) { showPathList(); return; }

    pathTitle.textContent = path.name || 'Caminho';
    pathBackBtn.classList.remove('hidden');
    pathListView.classList.add('hidden');
    stepEditView.classList.add('hidden');
    pathStepsView.classList.remove('hidden');

    document.getElementById('pathNameInput').value = path.name;

    renderPathSteps();
  }

  function describeStep(step) {
    if (step.type === 'wait') return 'Aguardar ' + step.duration + 'ms';
    var modeTxt = step.mode === 'abs' ? ('ir ate ' + step.value + '°') : ('mover ' + step.value + '°');
    return modeTxt + ' a ' + step.speed + '°/s';
  }

  function renderPathSteps() {
    var path = findPath(editingPathId);
    var list = document.getElementById('pathStepsList');
    list.innerHTML = '';
    path.steps.forEach(function (step, idx) {
      var row = document.createElement('div');
      row.className = 'slot-row';
      var info = document.createElement('div');
      info.className = 'slot-info';
      var name = document.createElement('div');
      name.className = 'slot-name';
      name.textContent = (idx === 0 ? 'Posicao inicial' : (step.type === 'move' ? 'Posicao ' + idx : 'Pausa'));
      var sub = document.createElement('div');
      sub.className = 'slot-sub';
      sub.textContent = describeStep(step);
      info.appendChild(name); info.appendChild(sub);
      row.appendChild(info);

      var actions = document.createElement('div');
      actions.className = 'step-actions';
      var upBtn = document.createElement('button');
      upBtn.className = 'mini-icon-btn';
      upBtn.textContent = '↑';
      upBtn.addEventListener('click', function (e) { e.stopPropagation(); moveStep(idx, -1); });
      var downBtn = document.createElement('button');
      downBtn.className = 'mini-icon-btn';
      downBtn.textContent = '↓';
      downBtn.addEventListener('click', function (e) { e.stopPropagation(); moveStep(idx, 1); });
      actions.appendChild(upBtn); actions.appendChild(downBtn);
      row.appendChild(actions);

      row.addEventListener('click', function () { openStepEditor(idx); });
      list.appendChild(row);
    });
  }

  function moveStep(idx, dir) {
    var path = findPath(editingPathId);
    var newIdx = idx + dir;
    if (newIdx < 0 || newIdx >= path.steps.length) return;
    var tmp = path.steps[idx];
    path.steps[idx] = path.steps[newIdx];
    path.steps[newIdx] = tmp;
    renderPathSteps();
  }

  document.getElementById('addMoveStepBtn').addEventListener('click', function () {
    var path = findPath(editingPathId);
    path.steps.push({ type: 'move', mode: 'abs', value: 90, speed: 60 });
    openStepEditor(path.steps.length - 1);
  });
  document.getElementById('addWaitStepBtn').addEventListener('click', function () {
    var path = findPath(editingPathId);
    path.steps.push({ type: 'wait', duration: 1000 });
    openStepEditor(path.steps.length - 1);
  });

  function openStepEditor(idx) {
    editingStepIndex = idx;
    var path = findPath(editingPathId);
    var step = path.steps[idx];

    pathTitle.textContent = 'Passo ' + (idx + 1);
    pathBackBtn.classList.remove('hidden');
    pathStepsView.classList.add('hidden');
    stepEditView.classList.remove('hidden');

    document.getElementById('stepType').value = step.type;
    updateStepEditVisibility();
    updateStepValueRange();

    if (step.type === 'move') {
      document.getElementById('stepMode').value = step.mode;
      document.getElementById('stepValue').value = step.value;
      document.getElementById('stepValueVal').textContent = step.value;
      document.getElementById('stepSpeed').value = step.speed;
      document.getElementById('stepSpeedVal').textContent = step.speed;
    } else {
      document.getElementById('stepWait').value = step.duration;
      document.getElementById('stepWaitVal').textContent = step.duration;
    }
  }

  function updateStepEditVisibility() {
    var isMove = document.getElementById('stepType').value === 'move';
    document.getElementById('stepModeGroup').style.display = isMove ? '' : 'none';
    document.getElementById('stepValueGroup').style.display = isMove ? '' : 'none';
    document.getElementById('stepSpeedGroup').style.display = isMove ? '' : 'none';
    document.getElementById('stepWaitGroup').style.display = isMove ? 'none' : '';
  }
  function updateStepValueRange() {
    var stepValueEl = document.getElementById('stepValue');
    if (document.getElementById('stepMode').value === 'rel') {
      stepValueEl.min = -180; stepValueEl.max = 180;
    } else {
      stepValueEl.min = 0; stepValueEl.max = 180;
    }
    var v = Math.max(parseFloat(stepValueEl.min), Math.min(parseFloat(stepValueEl.max), parseFloat(stepValueEl.value) || 0));
    stepValueEl.value = v;
    document.getElementById('stepValueVal').textContent = v;
  }
  document.getElementById('stepType').addEventListener('change', updateStepEditVisibility);
  document.getElementById('stepMode').addEventListener('change', updateStepValueRange);

  var stepValueInput = document.getElementById('stepValue');
  var stepValueVal = document.getElementById('stepValueVal');
  stepValueInput.addEventListener('input', function () { stepValueVal.textContent = stepValueInput.value; });
  bindEditableValue(stepValueInput, stepValueVal);

  var stepSpeedInput = document.getElementById('stepSpeed');
  var stepSpeedVal = document.getElementById('stepSpeedVal');
  stepSpeedInput.addEventListener('input', function () { stepSpeedVal.textContent = stepSpeedInput.value; });
  bindEditableValue(stepSpeedInput, stepSpeedVal);

  var stepWaitInput = document.getElementById('stepWait');
  var stepWaitVal = document.getElementById('stepWaitVal');
  stepWaitInput.addEventListener('input', function () { stepWaitVal.textContent = stepWaitInput.value; });
  bindEditableValue(stepWaitInput, stepWaitVal);

  document.getElementById('captureStepBtn').addEventListener('click', function () {
    if (selectedConfigId === null || !sceneModels[selectedConfigId]) {
      alert('Selecione um servo na simulacao 3D primeiro -- a posicao atual dele sera capturada.');
      return;
    }
    var cfg = sceneModels[selectedConfigId].config;
    var angle = Math.round(currentAngleOf(cfg.position - 1));
    document.getElementById('stepMode').value = 'abs';
    updateStepValueRange();
    stepValueInput.value = angle;
    stepValueVal.textContent = angle;
  });

  document.getElementById('stepSaveBtn').addEventListener('click', function () {
    var path = findPath(editingPathId);
    var type = document.getElementById('stepType').value;
    if (type === 'move') {
      path.steps[editingStepIndex] = {
        type: 'move',
        mode: document.getElementById('stepMode').value,
        value: parseFloat(document.getElementById('stepValue').value) || 0,
        speed: Math.max(1, parseFloat(document.getElementById('stepSpeed').value) || 60)
      };
    } else {
      path.steps[editingStepIndex] = {
        type: 'wait',
        duration: Math.max(0, parseInt(document.getElementById('stepWait').value, 10) || 0)
      };
    }
    showPathSteps(editingPathId);
  });

  document.getElementById('stepRemoveBtn').addEventListener('click', function () {
    var path = findPath(editingPathId);
    path.steps.splice(editingStepIndex, 1);
    showPathSteps(editingPathId);
  });

  document.getElementById('pathSaveBtn').addEventListener('click', function () {
    var path = findPath(editingPathId);
    path.name = document.getElementById('pathNameInput').value.trim() || path.name;
    savePathsLocal();
    pushPathsToArduino();
    updatePanelPathSection();
    showPathList();
  });

  function deletePath(id) {
    var p = findPath(id);
    if (!p) return;
    if (!confirm('Remover o caminho "' + (p.name || 'Sem nome') + '"?')) return;
    paths = paths.filter(function (path) { return path.id !== id; });
    servoConfigs.forEach(function (c) { if (c.pathId === id) c.pathId = null; });
    saveConfigs();
    pushServosToArduino();
    savePathsLocal();
    pushPathsToArduino();
    updatePanelPathSection();
    showPathList();
  }

  document.getElementById('pathRemoveBtn').addEventListener('click', function () {
    deletePath(editingPathId);
  });

  // ---------- Editor de execucao de caminhos (uma sequencia por servo) ----------
  var execOverlay = document.getElementById('execOverlay');
  var execListView = document.getElementById('execListView');
  var execStepsView = document.getElementById('execStepsView');
  var execStepEditView = document.getElementById('execStepEditView');
  var execTitle = document.getElementById('execTitle');
  var execBackBtn = document.getElementById('execBackBtn');
  var execCloseBtn = document.getElementById('execCloseBtn');
  var editingExecConfigId = null;
  var editingExecStepIndex = null;

  document.getElementById('menuExecBtn').addEventListener('click', function () {
    menuOverlay.classList.add('hidden');
    openExecOverlay();
  });

  function openExecOverlay() {
    showExecList();
    execOverlay.classList.remove('hidden');
  }
  execCloseBtn.addEventListener('click', function () { execOverlay.classList.add('hidden'); });
  execBackBtn.addEventListener('click', function () {
    if (!execStepEditView.classList.contains('hidden')) {
      showExecSteps(editingExecConfigId);
    } else {
      showExecList();
    }
  });

  function showExecList() {
    editingExecConfigId = null;
    execTitle.textContent = 'Configurar execucao de caminhos';
    execBackBtn.classList.add('hidden');
    execStepEditView.classList.add('hidden');
    execStepsView.classList.add('hidden');
    execListView.classList.remove('hidden');

    execListView.innerHTML = '';
    if (servoConfigs.length === 0) {
      var msg = document.createElement('div');
      msg.className = 'slot-sub';
      msg.textContent = 'Nenhum servo configurado ainda. Configure servos primeiro no menu.';
      execListView.appendChild(msg);
      return;
    }
    servoConfigs.slice().sort(function (a, b) { return a.position - b.position; }).forEach(function (cfg) {
      var exec = cfg.execution;
      var row = document.createElement('div');
      row.className = 'slot-row';
      var swatch = document.createElement('div');
      swatch.className = 'slot-swatch';
      swatch.style.background = hexColor(cfg.colorHex);
      var info = document.createElement('div');
      info.className = 'slot-info';
      var name = document.createElement('div');
      name.className = 'slot-name';
      name.textContent = cfg.name || ('Servo ' + cfg.position);
      var sub = document.createElement('div');
      sub.className = 'slot-sub';
      sub.textContent = exec && exec.steps.length
        ? (exec.steps.length + ' itens' + (exec.repeat ? ' - repete' : ''))
        : 'Sem execucao configurada';
      info.appendChild(name); info.appendChild(sub);
      row.appendChild(swatch); row.appendChild(info);
      row.addEventListener('click', function () { showExecSteps(cfg.id); });
      execListView.appendChild(row);
    });
  }

  function currentExecConfig() {
    return servoConfigs.filter(function (c) { return c.id === editingExecConfigId; })[0];
  }

  function showExecSteps(configId) {
    editingExecConfigId = configId;
    var cfg = servoConfigs.filter(function (c) { return c.id === configId; })[0];
    if (!cfg) { showExecList(); return; }
    var exec = getOrCreateExecution(cfg);

    execTitle.textContent = cfg.name || ('Servo ' + cfg.position);
    execBackBtn.classList.remove('hidden');
    execListView.classList.add('hidden');
    execStepEditView.classList.add('hidden');
    execStepsView.classList.remove('hidden');

    document.getElementById('execRepeat').checked = exec.repeat;
    renderExecSteps();
  }

  function describeExecStep(step) {
    if (step.type === 'delay') return 'Aguardar ' + step.duration + 'ms';
    var p = findPath(step.pathId);
    return p ? (p.name || 'Sem nome') : 'Caminho removido';
  }

  function renderExecSteps() {
    var exec = getOrCreateExecution(currentExecConfig());
    var list = document.getElementById('execStepsList');
    list.innerHTML = '';
    exec.steps.forEach(function (step, idx) {
      var row = document.createElement('div');
      row.className = 'slot-row';
      var info = document.createElement('div');
      info.className = 'slot-info';
      var name = document.createElement('div');
      name.className = 'slot-name';
      name.textContent = (step.type === 'delay' ? 'Delay ' : 'Caminho ') + (idx + 1);
      var sub = document.createElement('div');
      sub.className = 'slot-sub';
      sub.textContent = describeExecStep(step);
      info.appendChild(name); info.appendChild(sub);
      row.appendChild(info);

      var actions = document.createElement('div');
      actions.className = 'step-actions';
      var upBtn = document.createElement('button');
      upBtn.className = 'mini-icon-btn';
      upBtn.textContent = '↑';
      upBtn.addEventListener('click', function (e) { e.stopPropagation(); moveExecStep(idx, -1); });
      var downBtn = document.createElement('button');
      downBtn.className = 'mini-icon-btn';
      downBtn.textContent = '↓';
      downBtn.addEventListener('click', function (e) { e.stopPropagation(); moveExecStep(idx, 1); });
      actions.appendChild(upBtn); actions.appendChild(downBtn);
      row.appendChild(actions);

      row.addEventListener('click', function () { openExecStepEditor(idx); });
      list.appendChild(row);
    });
  }

  function moveExecStep(idx, dir) {
    var exec = getOrCreateExecution(currentExecConfig());
    var newIdx = idx + dir;
    if (newIdx < 0 || newIdx >= exec.steps.length) return;
    var tmp = exec.steps[idx];
    exec.steps[idx] = exec.steps[newIdx];
    exec.steps[newIdx] = tmp;
    renderExecSteps();
  }

  document.getElementById('addExecPathBtn').addEventListener('click', function () {
    var exec = getOrCreateExecution(currentExecConfig());
    exec.steps.push({ type: 'path', pathId: paths.length ? paths[0].id : null });
    openExecStepEditor(exec.steps.length - 1);
  });
  document.getElementById('addExecDelayBtn').addEventListener('click', function () {
    var exec = getOrCreateExecution(currentExecConfig());
    exec.steps.push({ type: 'delay', duration: 1000 });
    openExecStepEditor(exec.steps.length - 1);
  });

  function openExecStepEditor(idx) {
    editingExecStepIndex = idx;
    var exec = getOrCreateExecution(currentExecConfig());
    var step = exec.steps[idx];

    execTitle.textContent = (step.type === 'delay' ? 'Delay ' : 'Caminho ') + (idx + 1);
    execBackBtn.classList.remove('hidden');
    execStepsView.classList.add('hidden');
    execStepEditView.classList.remove('hidden');

    var isPath = step.type === 'path';
    document.getElementById('execStepPathGroup').style.display = isPath ? '' : 'none';
    document.getElementById('execStepDelayGroup').style.display = isPath ? 'none' : '';

    if (isPath) {
      var sel = document.getElementById('execStepPathSelect');
      sel.innerHTML = '';
      if (!paths.length) {
        var opt = document.createElement('option');
        opt.value = '';
        opt.textContent = 'Nenhum caminho salvo';
        sel.appendChild(opt);
      } else {
        paths.forEach(function (p) {
          var opt = document.createElement('option');
          opt.value = p.id;
          opt.textContent = p.name || 'Sem nome';
          sel.appendChild(opt);
        });
      }
      sel.value = step.pathId || '';
    } else {
      document.getElementById('execStepDelay').value = step.duration;
      document.getElementById('execStepDelayVal').textContent = step.duration;
    }
  }

  var execStepDelayInput = document.getElementById('execStepDelay');
  var execStepDelayVal = document.getElementById('execStepDelayVal');
  execStepDelayInput.addEventListener('input', function () { execStepDelayVal.textContent = execStepDelayInput.value; });
  bindEditableValue(execStepDelayInput, execStepDelayVal);

  document.getElementById('execStepSaveBtn').addEventListener('click', function () {
    var exec = getOrCreateExecution(currentExecConfig());
    var step = exec.steps[editingExecStepIndex];
    if (step.type === 'path') {
      step.pathId = document.getElementById('execStepPathSelect').value || null;
    } else {
      step.duration = Math.max(0, parseInt(document.getElementById('execStepDelay').value, 10) || 0);
    }
    showExecSteps(editingExecConfigId);
  });

  document.getElementById('execStepRemoveBtn').addEventListener('click', function () {
    var exec = getOrCreateExecution(currentExecConfig());
    exec.steps.splice(editingExecStepIndex, 1);
    showExecSteps(editingExecConfigId);
  });

  document.getElementById('execSaveBtn').addEventListener('click', function () {
    var exec = getOrCreateExecution(currentExecConfig());
    exec.repeat = document.getElementById('execRepeat').checked;
    saveConfigs();
    pushServosToArduino();
    showExecList();
  });

  document.getElementById('execClearBtn').addEventListener('click', function () {
    if (!confirm('Limpar a execucao configurada para este servo?')) return;
    var cfg = currentExecConfig();
    cfg.execution = { steps: [], repeat: false };
    saveConfigs();
    pushServosToArduino();
    showExecList();
  });

  // ---------- Player dos caminhos (repeticao / ida-e-volta / infinito) ----------
  // Um playback por servo (chave = configId), pra permitir varios servos
  // tocando ao mesmo tempo (usado pela execucao de caminhos multi-servo).
  var activePlaybacks = {};

  // No modo simulacao nao ha Arduino real, entao o playback continua sendo
  // conduzido aqui no navegador (activePlaybacks). Fora da simulacao, quem
  // manda e quem sabe se esta tocando e o proprio Arduino (via /status).
  function isSlotPlaying(configId) {
    var entry = sceneModels[configId];
    if (!entry) return false;
    if (simulationMode) return !!activePlaybacks[configId];
    var slot = entry.config.position - 1;
    return !!playingSlots[slot];
  }

  function updatePlayIcon() {
    var playing = selectedConfigId !== null && isSlotPlaying(selectedConfigId);
    document.getElementById('playIcon').style.display = playing ? 'none' : '';
    document.getElementById('stopIcon').style.display = playing ? '' : 'none';
  }

  function updatePanelPathSection() {
    var row = document.getElementById('panelPathRow');
    if (selectedConfigId === null || !sceneModels[selectedConfigId]) { row.classList.add('hidden'); return; }
    row.classList.remove('hidden');
    var cfg = sceneModels[selectedConfigId].config;

    var select = document.getElementById('panelPathSelect');
    var prevValue = cfg.pathId || '';
    select.innerHTML = '';
    var noneOpt = document.createElement('option');
    noneOpt.value = '';
    noneOpt.textContent = paths.length ? 'Nenhum' : 'Nenhum caminho salvo (crie um no menu)';
    select.appendChild(noneOpt);
    paths.forEach(function (p) {
      var opt = document.createElement('option');
      opt.value = p.id;
      opt.textContent = p.name || 'Sem nome';
      select.appendChild(opt);
    });
    select.value = findPath(prevValue) ? prevValue : '';
    if (select.value !== prevValue) { cfg.pathId = select.value || null; saveConfigs(); }

    var path = findPath(cfg.pathId);
    var controls = document.getElementById('panelPathControls');
    if (!path || !path.steps.length) {
      controls.classList.add('hidden');
      return;
    }
    controls.classList.remove('hidden');
    document.getElementById('panelPathInfo').textContent = path.steps.length + ' passos';
    updatePlayIcon();
  }

  document.getElementById('panelPathSelect').addEventListener('change', function () {
    if (selectedConfigId === null || !sceneModels[selectedConfigId]) return;
    var cfg = sceneModels[selectedConfigId].config;
    cfg.pathId = this.value || null;
    saveConfigs();
    pushServosToArduino();
    updatePanelPathSection();
  });

  document.getElementById('playPathBtn').addEventListener('click', function () {
    if (selectedConfigId === null) return;
    var cfg = sceneModels[selectedConfigId].config;
    var slot = cfg.position - 1;

    if (isSlotPlaying(selectedConfigId)) {
      if (simulationMode) {
        stopPlayback(selectedConfigId);
      } else {
        fetch('/stopPlayback?slot=' + slot).catch(function () {});
        playingSlots[slot] = false;
      }
      updatePlayIcon();
      return;
    }

    var path = findPath(cfg.pathId);
    if (!path || !path.steps.length) return;
    var repeatMode = document.getElementById('panelRepeatMode').value;
    var infinite = document.getElementById('panelInfinite').checked;
    var count = Math.max(1, parseInt(document.getElementById('panelRepeatCount').value, 10) || 1);

    if (simulationMode) {
      startPlayback(selectedConfigId, path.id, repeatMode, infinite ? Infinity : count);
    } else {
      var url = '/play?slot=' + slot + '&pathId=' + path.id + '&repeat=' + repeatMode + '&count=' + (infinite ? 0 : count);
      fetch(url).catch(function () {});
      playingSlots[slot] = true;
      updatePlayIcon();
    }
  });

  function startPlayback(configId, pathId, repeatMode, repeatsRemaining) {
    stopPlayback(configId);
    var path = findPath(pathId);
    if (!path || !path.steps.length) return;
    activePlaybacks[configId] = {
      kind: 'path',
      configId: configId,
      pathId: pathId,
      direction: 1,
      stepIndex: 0,
      repeatMode: repeatMode,
      repeatsRemaining: repeatsRemaining,
      timer: null
    };
    updatePlayIcon();
    runPlaybackStep(configId);
  }

  function stopPlayback(configId) {
    var pb = activePlaybacks[configId];
    if (!pb) return;
    if (pb.timer) clearTimeout(pb.timer);
    delete activePlaybacks[configId];
    updatePlayIcon();
  }

  function stopAllPlaybacks() {
    Object.keys(activePlaybacks).forEach(function (id) { stopPlayback(id); });
  }

  function runPlaybackStep(configId) {
    var pb = activePlaybacks[configId];
    if (!pb || pb.kind !== 'path') return;
    var path = findPath(pb.pathId);
    var cfg = servoConfigs.filter(function (c) { return c.id === configId; })[0];
    if (!path || !cfg) { stopPlayback(configId); return; }
    var step = path.steps[pb.stepIndex];
    var slot = cfg.position - 1;

    if (step.type === 'wait') {
      pb.timer = setTimeout(function () { advancePlayback(configId, path.steps.length); }, step.duration);
      return;
    }

    var cur = currentAngleOf(slot);
    var target = step.mode === 'abs' ? step.value : cur + step.value;
    target = Math.max(0, Math.min(180, target));
    var distance = Math.abs(target - cur);
    var durationMs = (distance / Math.max(1, step.speed)) * 1000;

    sendMoveDirect(slot, step.mode, step.value, step.speed);

    pb.timer = setTimeout(function () { advancePlayback(configId, path.steps.length); }, durationMs + 40);
  }

  // Calcula o proximo passo do caminho avulso em reproducao. No modo
  // "ida-e-volta", ao bater numa ponta a gente inverte a direcao ANTES de
  // recalcular "next" a partir do passo atual -- assim o ultimo passo nao
  // e repetido duas vezes seguidas (uma indo, outra vindo).
  function advancePlayback(configId, length) {
    var pb = activePlaybacks[configId];
    if (!pb) return;
    var next = pb.stepIndex + pb.direction;
    if (next < 0 || next >= length) {
      if (pb.repeatMode === 'none') { stopPlayback(configId); return; }
      if (pb.repeatMode === 'pingpong') {
        pb.direction *= -1;
        next = pb.stepIndex + pb.direction;
      } else {
        pb.direction = 1;
        next = 0;
      }
      if (pb.repeatsRemaining !== Infinity) {
        pb.repeatsRemaining -= 1;
        if (pb.repeatsRemaining <= 0) { stopPlayback(configId); return; }
      }
    }
    pb.stepIndex = next;
    runPlaybackStep(configId);
  }

  // ---------- Player das execucoes (sequencia de caminhos por servo) ----------
  function getOrCreateExecution(cfg) {
    if (!cfg.execution) cfg.execution = { steps: [], repeat: false };
    return cfg.execution;
  }

  var playingExecutions = false;

  function updatePlayExecIcon() {
    document.getElementById('playExecIcon').style.display = playingExecutions ? 'none' : '';
    document.getElementById('stopExecIcon').style.display = playingExecutions ? '' : 'none';
  }

  document.getElementById('playExecutionsBtn').addEventListener('click', function () {
    if (playingExecutions) {
      if (simulationMode) {
        stopAllPlaybacks();
      } else {
        fetch('/stopPlayback').catch(function () {});
        playingSlots = playingSlots.map(function () { return false; });
      }
      playingExecutions = false;
    } else {
      if (simulationMode) {
        startExecutionsPlayback();
      } else {
        fetch('/playExec').catch(function () {});
      }
      playingExecutions = true;
    }
    updatePlayExecIcon();
    updatePlayIcon();
  });

  function startExecutionsPlayback() {
    stopAllPlaybacks();
    servoConfigs.forEach(function (cfg) {
      if (cfg.execution && cfg.execution.steps.length) {
        activePlaybacks[cfg.id] = { kind: 'exec', configId: cfg.id, execIndex: 0, timer: null };
        runExecStep(cfg.id);
      }
    });
    updatePlayIcon();
  }

  function runExecStep(configId) {
    var pb = activePlaybacks[configId];
    if (!pb || pb.kind !== 'exec') return;
    var cfg = servoConfigs.filter(function (c) { return c.id === configId; })[0];
    if (!cfg || !cfg.execution) { stopPlayback(configId); return; }
    var exec = cfg.execution;

    if (pb.execIndex >= exec.steps.length) {
      if (exec.repeat && exec.steps.length) {
        pb.execIndex = 0;
      } else {
        stopPlayback(configId);
        return;
      }
    }

    var step = exec.steps[pb.execIndex];
    if (step.type === 'delay') {
      pb.timer = setTimeout(function () {
        pb.execIndex += 1;
        runExecStep(configId);
      }, step.duration);
      return;
    }

    var path = findPath(step.pathId);
    if (!path || !path.steps.length) {
      pb.execIndex += 1;
      runExecStep(configId);
      return;
    }
    runExecPathStep(configId, path, 0);
  }

  function runExecPathStep(configId, path, stepIdx) {
    var pb = activePlaybacks[configId];
    if (!pb || pb.kind !== 'exec') return;
    var cfg = servoConfigs.filter(function (c) { return c.id === configId; })[0];
    if (!cfg) { stopPlayback(configId); return; }

    if (stepIdx >= path.steps.length) {
      pb.execIndex += 1;
      runExecStep(configId);
      return;
    }

    var slot = cfg.position - 1;
    var step = path.steps[stepIdx];

    if (step.type === 'wait') {
      pb.timer = setTimeout(function () {
        runExecPathStep(configId, path, stepIdx + 1);
      }, step.duration);
      return;
    }

    var cur = currentAngleOf(slot);
    var target = step.mode === 'abs' ? step.value : cur + step.value;
    target = Math.max(0, Math.min(180, target));
    var distance = Math.abs(target - cur);
    var durationMs = (distance / Math.max(1, step.speed)) * 1000;

    sendMoveDirect(slot, step.mode, step.value, step.speed);

    pb.timer = setTimeout(function () {
      runExecPathStep(configId, path, stepIdx + 1);
    }, durationMs + 40);
  }

  // ---------- Inicializacao ----------
  initServoConfigsFromArduino();
  } // fim de initMainApp()
})();
</script>
</body>
</html>
)HTMLPAGE";

#endif
