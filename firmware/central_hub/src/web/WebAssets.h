#pragma once

#include <pgmspace.h>

namespace WebAssets {

inline const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Central IoT — Broker MQTT</title>
<style>
:root{
  --bg:#090f1d;--bg2:#0f172a;--card:#131f33;--card-hi:#182741;
  --border:#22324d;--border-hi:#334a70;--text:#e6edf7;--muted:#8fa3bf;
  --accent:#38bdf8;--ok:#22c55e;--warn:#f59e0b;--err:#ef4444;
  --radius:12px;--mono:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;
  --sans:system-ui,-apple-system,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;
}
*{box-sizing:border-box;margin:0;padding:0}
body{background:radial-gradient(circle at top right,#112240 0%,var(--bg) 55%);color:var(--text);font-family:var(--sans);font-size:14px;line-height:1.45;min-height:100vh}
button,input,select{font-family:inherit;font-size:inherit;color:inherit}
button{cursor:pointer}
.app{max-width:1280px;margin:0 auto;padding:16px 16px 48px}

/* Top Bar */
.topbar{background:rgba(15,23,42,.92);border:1px solid var(--border);border-radius:var(--radius);padding:14px 16px;margin-bottom:16px;display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:12px;backdrop-filter:blur(8px)}
.brand{display:flex;align-items:center;gap:12px;min-width:210px}
.logo{width:38px;height:38px;border-radius:10px;background:linear-gradient(135deg,#0284c7,#22d3ee);display:grid;place-items:center;font-weight:800;font-size:16px;color:#04111f;flex-shrink:0;box-shadow:0 0 18px rgba(56,189,248,.28)}
.brand h1{font-size:17px;font-weight:700;letter-spacing:-.01em}
.brand .sub{font-size:11.5px;color:var(--muted);font-family:var(--mono)}
.status-strip{display:flex;flex-wrap:wrap;align-items:center;gap:8px}
.badge{display:inline-flex;align-items:center;gap:6px;padding:5px 10px;border-radius:999px;background:var(--card);border:1px solid var(--border);font-size:12px;color:var(--text);white-space:nowrap}
.badge.clickable{cursor:pointer;transition:border-color .15s,background .15s}
.badge.clickable:hover{border-color:var(--accent);background:var(--card-hi)}
.badge.logout{color:var(--muted)}
.badge.logout:hover{border-color:rgba(239,68,68,.55);color:#fca5a5;background:rgba(239,68,68,.12)}
.dot{width:8px;height:8px;border-radius:50%;background:var(--muted);flex-shrink:0}
.dot.ok{background:var(--ok);box-shadow:0 0 8px rgba(34,197,94,.65)}
.dot.warn{background:var(--warn);box-shadow:0 0 8px rgba(245,158,11,.65)}
.dot.err{background:var(--err);box-shadow:0 0 8px rgba(239,68,68,.65)}

.quick-controls{display:flex;flex-wrap:wrap;align-items:center;gap:12px;width:100%;padding-top:10px;border-top:1px solid rgba(34,50,77,.65)}
.ctrl-group{display:flex;align-items:center;gap:8px;font-size:12.5px;color:var(--muted)}
.ctrl-group input[type=range]{accent-color:var(--accent);width:110px;cursor:pointer}
.page-pills{display:flex;flex-wrap:wrap;gap:6px}
.pill{padding:4px 10px;border-radius:8px;border:1px solid var(--border);background:var(--card);color:var(--muted);font-size:12px;font-weight:600;transition:all .15s}
.pill:hover{border-color:var(--border-hi);color:var(--text)}
.pill.active{background:rgba(56,189,248,.16);border-color:var(--accent);color:#e0f2fe}

/* Tabs */
.tabs{display:flex;flex-wrap:wrap;gap:8px;margin-bottom:16px}
.tab-btn{padding:10px 16px;border-radius:10px;border:1px solid var(--border);background:var(--bg2);color:var(--muted);font-weight:600;display:inline-flex;align-items:center;gap:8px;transition:all .15s}
.tab-btn:hover{border-color:var(--border-hi);color:var(--text)}
.tab-btn.active{background:linear-gradient(180deg,#1a2c48,#132138);border-color:var(--accent);color:#fff;box-shadow:0 4px 14px rgba(2,132,199,.18)}
.tab-count{padding:1px 7px;border-radius:999px;background:rgba(56,189,248,.18);color:#7dd3fc;font-size:11px;font-family:var(--mono)}
.tab-panel{display:none}
.tab-panel.active{display:block}

/* Common Buttons & Panels */
.panel{background:var(--bg2);border:1px solid var(--border);border-radius:var(--radius);padding:16px;margin-bottom:16px}
.panel-head{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:10px;margin-bottom:14px}
.panel-title{font-size:15px;font-weight:700;display:flex;align-items:center;gap:8px}
.muted{color:var(--muted)}
.mono{font-family:var(--mono)}
.btn{padding:8px 14px;border-radius:9px;border:1px solid var(--border-hi);background:var(--card);color:var(--text);font-weight:600;font-size:13px;display:inline-flex;align-items:center;gap:6px;transition:all .15s}
.btn:hover{background:var(--card-hi);border-color:var(--accent)}
.btn:disabled{opacity:.5;cursor:not-allowed}
.btn-primary{background:linear-gradient(135deg,#0284c7,#0ea5e9);border-color:#38bdf8;color:#fff}
.btn-primary:hover{filter:brightness(1.08);border-color:#7dd3fc}
.btn-success{background:linear-gradient(135deg,#15803d,#16a34a);border-color:#22c55e;color:#fff}
.btn-success:hover{filter:brightness(1.08)}
.btn-danger{background:rgba(239,68,68,.12);border-color:rgba(239,68,68,.45);color:#fca5a5}
.btn-danger:hover{background:rgba(239,68,68,.24);border-color:var(--err)}
.btn-sm{padding:5px 9px;font-size:12px;border-radius:7px}

/* Dashboard Cards */
.cards-grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(240px,1fr));gap:14px;margin-bottom:18px}
.metric-card{position:relative;background:var(--card);border:1px solid var(--border);border-radius:var(--radius);padding:14px 15px 12px 17px;cursor:pointer;overflow:hidden;transition:transform .14s,border-color .15s,box-shadow .15s}
.metric-card::before{content:"";position:absolute;left:0;top:0;bottom:0;width:4px;background:var(--card-accent,var(--accent))}
.metric-card:hover{transform:translateY(-2px);border-color:var(--border-hi);box-shadow:0 8px 22px rgba(0,0,0,.28)}
.metric-card.selected{border-color:var(--accent);box-shadow:0 0 0 1px rgba(56,189,248,.45),0 10px 24px rgba(0,0,0,.32)}
.metric-card.alert-high,.metric-card.alert-low{border-color:var(--err);box-shadow:0 0 0 1px rgba(239,68,68,.55),0 0 20px rgba(239,68,68,.18)}
.metric-card.stale{opacity:.78}
.mc-top{display:flex;align-items:flex-start;justify-content:space-between;gap:8px;margin-bottom:10px}
.mc-title{font-weight:700;font-size:14px;color:var(--text)}
.mc-tags{display:flex;gap:5px;flex-wrap:wrap;justify-content:flex-end}
.mini-tag{font-size:10.5px;padding:2px 6px;border-radius:6px;background:rgba(148,163,184,.12);color:var(--muted);font-family:var(--mono)}
.mini-tag.alert{background:rgba(239,68,68,.2);color:#fecaca;font-weight:700}
.mini-tag.stale{background:rgba(245,158,11,.18);color:#fde68a}
.mc-value-row{display:flex;align-items:baseline;gap:6px;margin-bottom:10px;min-height:42px}
.mc-value{font-size:32px;font-weight:800;letter-spacing:-.02em;font-family:var(--mono);line-height:1.1;word-break:break-word}
.mc-value.text-val{font-size:20px}
.mc-unit{font-size:15px;font-weight:600;color:var(--muted)}
.mc-foot{display:flex;align-items:center;justify-content:space-between;gap:8px;padding-top:8px;border-top:1px solid rgba(34,50,77,.65);font-size:11.5px;color:var(--muted)}
.mc-topic{overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-family:var(--mono)}

/* History Chart Panel */
.history-controls{display:flex;flex-wrap:wrap;align-items:center;gap:8px}
.stats-row{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:10px;margin-bottom:14px}
.stat-box{background:var(--card);border:1px solid var(--border);border-radius:10px;padding:10px 12px}
.stat-label{font-size:11px;color:var(--muted);text-transform:uppercase;letter-spacing:.04em}
.stat-val{font-size:18px;font-weight:700;font-family:var(--mono);margin-top:2px}
.chart-wrap{position:relative;width:100%;height:300px;background:#0a1222;border:1px solid var(--border);border-radius:10px;overflow:hidden}
.chart-wrap canvas{width:100%;height:100%;display:block}
.chart-tooltip{position:absolute;pointer-events:none;background:rgba(15,23,42,.95);border:1px solid var(--accent);border-radius:8px;padding:7px 10px;font-size:12px;box-shadow:0 8px 20px rgba(0,0,0,.45);display:none;z-index:5;white-space:nowrap}
.chart-empty{position:absolute;inset:0;display:grid;place-items:center;color:var(--muted);font-size:13.5px;text-align:center;padding:16px}

/* Forms & Editor */
.form-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:12px}
.field{display:flex;flex-direction:column;gap:5px}
.field label{font-size:12px;color:var(--muted);font-weight:600}
.field input[type=text],.field input[type=number],.field select{background:#0a1222;border:1px solid var(--border-hi);border-radius:8px;padding:8px 10px;color:var(--text);outline:none;transition:border-color .15s}
.field input:focus,.field select:focus{border-color:var(--accent)}
.field-hint{font-size:11px;color:var(--muted)}
.check-row{display:flex;flex-wrap:wrap;gap:18px;align-items:center;padding:6px 0}
.check-label{display:inline-flex;align-items:center;gap:8px;cursor:pointer;font-size:13px}
.check-label input{width:16px;height:16px;accent-color:var(--accent)}
.color-row{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.color-row input[type=color]{width:38px;height:34px;border:1px solid var(--border-hi);border-radius:7px;background:transparent;padding:2px;cursor:pointer}
.swatch{width:22px;height:22px;border-radius:6px;border:2px solid transparent;cursor:pointer}
.swatch:hover{transform:scale(1.1);border-color:#fff}

.screen-preview-wrap{margin-top:12px;padding-top:12px;border-top:1px solid rgba(34,50,77,.65);display:flex;flex-wrap:wrap;align-items:center;gap:14px}
.screen-preview{width:240px;height:136px;background:#050a14;border:2px solid var(--border-hi);border-radius:8px;padding:6px;display:flex;flex-direction:column;gap:4px}
.sp-bar{height:14px;background:#132138;border-radius:4px;font-size:9px;color:var(--muted);display:flex;align-items:center;justify-content:space-between;padding:0 6px;font-family:var(--mono)}
.sp-grid{flex:1;display:grid;gap:4px}
.sp-cell{background:#122036;border:1px solid #263b5e;border-radius:4px;display:grid;place-items:center;font-size:10px;color:#93c5fd;font-family:var(--mono);overflow:hidden;padding:2px;text-align:center}

.widget-list{display:flex;flex-direction:column;gap:8px}
.w-row{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:10px;padding:11px 13px;background:var(--card);border:1px solid var(--border);border-radius:10px}
.w-row-main{display:flex;align-items:center;gap:11px;min-width:220px;flex:1}
.w-color{width:12px;height:36px;border-radius:6px;flex-shrink:0}
.w-meta{display:flex;flex-direction:column;gap:2px;min-width:0}
.w-name{font-weight:700;font-size:14px;display:flex;align-items:center;gap:7px;flex-wrap:wrap}
.w-path{font-size:12px;color:var(--muted);font-family:var(--mono);word-break:break-all}
.w-actions{display:flex;flex-wrap:wrap;gap:6px}
.editor-box{background:#0b1426;border:1px solid var(--accent);border-radius:var(--radius);padding:16px;margin-bottom:16px}
.unsaved-badge{padding:4px 10px;border-radius:999px;background:rgba(245,158,11,.18);border:1px solid rgba(245,158,11,.5);color:#fde68a;font-size:12px;font-weight:600;display:none}
.unsaved-badge.show{display:inline-flex;align-items:center;gap:6px}

/* Topics Discovery */
.topic-list{display:flex;flex-direction:column;gap:10px}
.topic-card{background:var(--card);border:1px solid var(--border);border-radius:10px;padding:13px 14px}
.topic-head{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:8px;margin-bottom:8px}
.topic-name{font-family:var(--mono);font-weight:700;font-size:13.5px;color:#7dd3fc;word-break:break-all}
.topic-payload{background:#091120;border:1px solid var(--border);border-radius:8px;padding:8px 10px;font-family:var(--mono);font-size:12px;color:#cbd5e1;overflow-x:auto;white-space:pre-wrap;word-break:break-all;max-height:110px;margin-bottom:10px}
.chips{display:flex;flex-wrap:wrap;gap:7px;align-items:center}
.chip{padding:5px 10px;border-radius:999px;border:1px solid rgba(56,189,248,.4);background:rgba(56,189,248,.12);color:#bae6fd;font-family:var(--mono);font-size:12px;transition:all .15s}
.chip:hover{background:rgba(56,189,248,.26);border-color:var(--accent);color:#fff;transform:translateY(-1px)}
.chip.raw-chip{border-color:rgba(148,163,184,.4);background:rgba(148,163,184,.12);color:#cbd5e1}
.chip.raw-chip:hover{border-color:#94a3b8;color:#fff}

/* Toast */
.toast-wrap{position:fixed;right:16px;bottom:16px;display:flex;flex-direction:column;gap:8px;z-index:100;max-width:340px}
.toast{background:#0f172a;border:1px solid var(--border-hi);border-left:4px solid var(--accent);color:var(--text);padding:11px 14px;border-radius:9px;box-shadow:0 10px 26px rgba(0,0,0,.45);font-size:13px;animation:fadeIn .18s ease}
.toast.ok{border-left-color:var(--ok)}
.toast.err{border-left-color:var(--err)}
.toast.warn{border-left-color:var(--warn)}
@keyframes fadeIn{from{opacity:0;transform:translateY(8px)}to{opacity:1;transform:none}}

.empty-state{padding:28px 16px;text-align:center;color:var(--muted);background:var(--card);border:1px dashed var(--border-hi);border-radius:10px}
.search-input{background:#0a1222;border:1px solid var(--border-hi);border-radius:8px;padding:7px 11px;color:var(--text);min-width:220px;outline:none}
.search-input:focus{border-color:var(--accent)}

@media(max-width:640px){
  .app{padding:10px 10px 36px}
  .mc-value{font-size:26px}
  .chart-wrap{height:240px}
}
</style>
</head>
<body>
<div class="app">
  <!-- Top Bar -->
  <header class="topbar">
    <div class="brand">
      <div class="logo">IoT</div>
      <div>
        <h1 id="hubTitle">Central IoT</h1>
        <div class="sub" id="hubSub">JC4827W543 • Carregando...</div>
      </div>
    </div>

    <div class="status-strip">
      <button type="button" class="badge clickable" id="brokerBadge" title="Clique para copiar o endereco do Broker MQTT">
        <span class="dot ok"></span>
        <span class="mono" id="brokerAddr">Broker: --:1883</span>
      </button>
      <div class="badge" id="sdBadge">
        <span class="dot" id="sdDot"></span>
        <span id="sdText">SD: --</span>
      </div>
      <div class="badge" id="netBadge">
        <span class="dot" id="netDot"></span>
        <span id="netText">Rede: --</span>
      </div>
      <button type="button" class="badge clickable logout" id="btnLogout" title="Encerrar sessão">Sair</button>
    </div>

    <div class="quick-controls">
      <div class="ctrl-group">
        <button type="button" class="pill active" id="btnScreenPower" title="Ligar/Desligar a tela física (mesmo efeito do botão SW1)">Tela: Ligada</button>
      </div>
      <div class="ctrl-group">
        <span>Brilho da Tela:</span>
        <input type="range" id="quickBrightness" min="5" max="100" value="85" aria-label="Brilho da tela">
        <span class="mono" id="quickBrightnessVal">85%</span>
      </div>
      <div class="ctrl-group">
        <span>Página Física:</span>
        <div class="page-pills" id="pagePills">
          <button type="button" class="pill active">Pág 1</button>
        </div>
      </div>
      <div class="ctrl-group" style="margin-left:auto">
        <span class="mono" id="sysStats">-- msgs • Uptime --</span>
      </div>
    </div>
  </header>

  <!-- Navigation Tabs -->
  <nav class="tabs" role="tablist">
    <button type="button" class="tab-btn active" data-tab="dashboard">Dashboard &amp; Histórico</button>
    <button type="button" class="tab-btn" data-tab="editor">Editor Modular (Tela 480×272 &amp; Web)</button>
    <button type="button" class="tab-btn" data-tab="topics">Tópicos MQTT <span class="tab-count" id="topicsCount">0</span></button>
  </nav>

  <!-- TAB 1: Dashboard & Historico -->
  <section id="tab-dashboard" class="tab-panel active">
    <div class="panel-head">
      <div class="panel-title">
        <span class="dot ok"></span>
        <span>Leituras ao Vivo</span>
        <span class="muted" style="font-size:12px;font-weight:400" id="lastUpdateText">Atualização automática a cada 5s</span>
      </div>
      <div style="display:flex;gap:8px;flex-wrap:wrap">
        <button type="button" class="btn btn-sm" id="btnRefreshLive">Atualizar Agora</button>
      </div>
    </div>

    <div class="cards-grid" id="liveCardsGrid">
      <div class="empty-state">Carregando widgets ao vivo...</div>
    </div>

    <div class="panel" id="historyPanel">
      <div class="panel-head">
        <div>
          <div class="panel-title">Histórico no Cartão SD — <span id="histWidgetTitle" style="color:var(--accent)">Selecione um card acima</span></div>
          <div class="muted mono" style="font-size:12px;margin-top:2px" id="histWidgetSub">Clique em qualquer card para visualizar o histórico gravado.</div>
        </div>
        <div class="history-controls">
          <div class="page-pills" id="periodPills">
            <button type="button" class="pill" data-hours="1">1h</button>
            <button type="button" class="pill" data-hours="6">6h</button>
            <button type="button" class="pill active" data-hours="24">24h</button>
            <button type="button" class="pill" data-hours="168">7d</button>
            <button type="button" class="pill" data-hours="720">30d</button>
            <button type="button" class="pill" data-hours="0">Tudo</button>
          </div>
          <button type="button" class="btn btn-sm" id="btnExportCsv" disabled>Exportar CSV</button>
        </div>
      </div>

      <div class="stats-row">
        <div class="stat-box"><div class="stat-label">Mínimo</div><div class="stat-val" id="statMin">--</div></div>
        <div class="stat-box"><div class="stat-label">Média</div><div class="stat-val" id="statAvg">--</div></div>
        <div class="stat-box"><div class="stat-label">Máximo</div><div class="stat-val" id="statMax">--</div></div>
        <div class="stat-box"><div class="stat-label">Registros</div><div class="stat-val" id="statCount">0</div></div>
      </div>

      <div class="chart-wrap" id="chartWrap">
        <canvas id="historyCanvas"></canvas>
        <div class="chart-tooltip" id="chartTooltip"></div>
        <div class="chart-empty" id="chartEmpty">Selecione um widget para carregar o gráfico histórico do Cartão SD.</div>
      </div>
    </div>
  </section>

  <!-- TAB 2: Editor Modular -->
  <section id="tab-editor" class="tab-panel">
    <div class="panel">
      <div class="panel-head">
        <div class="panel-title">
          <span>Configuração da Tela 480×272</span>
          <span class="unsaved-badge" id="unsavedBadge">Alterações não salvas</span>
        </div>
        <div style="display:flex;gap:8px;flex-wrap:wrap">
          <button type="button" class="btn" id="btnReloadLayout">Descartar</button>
          <button type="button" class="btn btn-success" id="btnSaveLayout">Salvar e Aplicar Agora</button>
        </div>
      </div>

      <div class="form-grid">
        <div class="field">
          <label for="cfgTitle">Título da Central</label>
          <input type="text" id="cfgTitle" maxlength="32" placeholder="Central IoT">
        </div>
        <div class="field">
          <label for="cfgCols">Colunas na Tela</label>
          <select id="cfgCols">
            <option value="1">1 coluna</option>
            <option value="2">2 colunas</option>
            <option value="3">3 colunas</option>
          </select>
        </div>
        <div class="field">
          <label for="cfgRows">Linhas na Tela</label>
          <select id="cfgRows">
            <option value="1">1 linha</option>
            <option value="2">2 linhas</option>
          </select>
        </div>
        <div class="field">
          <label for="cfgRotate">Rotação Automática de Páginas (s)</label>
          <input type="number" id="cfgRotate" min="0" max="3600" value="10">
          <span class="field-hint">0 = desativado (fixo na página atual)</span>
        </div>
        <div class="field">
          <label for="cfgBrightness">Brilho Padrão (%)</label>
          <input type="number" id="cfgBrightness" min="5" max="100" value="85">
        </div>
        <div class="field">
          <label for="cfgRotation">Orientação da Tela</label>
          <select id="cfgRotation">
            <option value="0">0° (Paisagem padrão)</option>
            <option value="2">180° (Invertida)</option>
          </select>
        </div>
        <div class="field">
          <label for="cfgTheme">Tema da Tela Física</label>
          <select id="cfgTheme">
            <option value="dark_hc">Alto Contraste Escuro (Preto Puro)</option>
            <option value="slate">Slate Escuro</option>
            <option value="light_hc">Alto Contraste Claro (Branco Puro)</option>
          </select>
        </div>
        <div class="field">
          <label for="cfgGamma">Gamma / Contraste das Cores: <strong id="cfgGammaVal">1.8</strong></label>
          <input type="range" id="cfgGamma" min="1.0" max="2.6" step="0.1" value="1.8">
          <span class="field-hint">Maior = cores mais vivas e profundas (LUT 256B, custo zero)</span>
        </div>
        <div class="field" style="justify-content:center">
          <label class="check-label" style="margin-top:16px">
            <input type="checkbox" id="cfgInvert"> Inverter Cores (Hardware INVON/INVOFF)
          </label>
          <span class="field-hint">Use apenas se o fundo escuro aparecer claro</span>
        </div>
      </div>

      <div class="screen-preview-wrap">
        <div class="screen-preview" aria-label="Prévia da grade 480x272">
          <div class="sp-bar"><span id="spTitle">Central IoT</span><span>480×272</span></div>
          <div class="sp-grid" id="spGrid"></div>
        </div>
        <div class="muted" style="font-size:12.5px;max-width:460px">
          Cada página da tela física comporta <strong id="spSlots" style="color:var(--text)">4</strong> widgets simultâneos. Ao clicar em <strong>Salvar e Aplicar Agora</strong>, as alterações são gravadas e aplicadas imediatamente na tela JC4827W543 e no painel Web.
        </div>
      </div>
    </div>

    <!-- Widget Form (Create / Edit) -->
    <div class="editor-box" id="widgetFormBox" style="display:none">
      <div class="panel-head">
        <div class="panel-title" id="wfHeading">Novo Widget</div>
        <button type="button" class="btn btn-sm" id="btnCancelWidget">Fechar</button>
      </div>
      <div class="form-grid">
        <div class="field">
          <label for="wfTitle">Título do Widget *</label>
          <input type="text" id="wfTitle" maxlength="32" placeholder="Ex.: Temperatura Sala">
        </div>
        <div class="field">
          <label for="wfTopic">Tópico MQTT *</label>
          <input type="text" id="wfTopic" placeholder="Ex.: sensores/sala/telemetry">
        </div>
        <div class="field">
          <label for="wfJsonPath">Caminho JSON (jsonPath)</label>
          <input type="text" id="wfJsonPath" placeholder="Ex.: temperature_c ou battery.voltage_v">
          <span class="field-hint">Deixe vazio para payload bruto</span>
        </div>
        <div class="field">
          <label for="wfUnit">Unidade</label>
          <input type="text" id="wfUnit" maxlength="10" placeholder="Ex.: °C, %, V, ppm">
        </div>
        <div class="field">
          <label for="wfDecimals">Casas Decimais</label>
          <input type="number" id="wfDecimals" min="0" max="4" value="2">
        </div>
        <div class="field">
          <label for="wfPage">Página na Tela (0 = Pág 1)</label>
          <input type="number" id="wfPage" min="0" max="15" value="0">
        </div>
        <div class="field">
          <label for="wfMinAlert">Alerta Mínimo (opcional)</label>
          <input type="number" id="wfMinAlert" step="any" placeholder="Desativado">
        </div>
        <div class="field">
          <label for="wfMaxAlert">Alerta Máximo (opcional)</label>
          <input type="number" id="wfMaxAlert" step="any" placeholder="Desativado">
        </div>
        <div class="field">
          <label for="wfColor">Cor de Destaque</label>
          <div class="color-row">
            <input type="color" id="wfColor" value="#38bdf8">
            <button type="button" class="swatch" data-color="#38bdf8" style="background:#38bdf8" title="Ciano"></button>
            <button type="button" class="swatch" data-color="#22c55e" style="background:#22c55e" title="Verde"></button>
            <button type="button" class="swatch" data-color="#f59e0b" style="background:#f59e0b" title="Âmbar"></button>
            <button type="button" class="swatch" data-color="#f43f5e" style="background:#f43f5e" title="Rosa"></button>
            <button type="button" class="swatch" data-color="#a855f7" style="background:#a855f7" title="Roxo"></button>
            <button type="button" class="swatch" data-color="#14b8a6" style="background:#14b8a6" title="Turquesa"></button>
          </div>
        </div>
      </div>

      <div class="check-row" style="margin-top:10px">
        <label class="check-label"><input type="checkbox" id="wfShowScreen" checked> Exibir na tela 480×272</label>
        <label class="check-label"><input type="checkbox" id="wfShowWeb" checked> Exibir no painel Web</label>
      </div>

      <div style="display:flex;gap:8px;margin-top:12px;flex-wrap:wrap">
        <button type="button" class="btn btn-primary" id="btnApplyWidget">Confirmar Widget</button>
        <button type="button" class="btn" id="btnCancelWidget2">Cancelar</button>
      </div>
    </div>

    <!-- Widget List -->
    <div class="panel">
      <div class="panel-head">
        <div class="panel-title">Widgets Configurados (<span id="editorWidgetCount">0</span>)</div>
        <button type="button" class="btn btn-primary" id="btnNewWidget">+ Novo Widget</button>
      </div>
      <div class="widget-list" id="editorWidgetList">
        <div class="empty-state">Nenhum widget configurado ainda.</div>
      </div>
    </div>
  </section>

  <!-- TAB 3: Topicos MQTT -->
  <section id="tab-topics" class="tab-panel">
    <div class="panel">
      <div class="panel-head">
        <div>
          <div class="panel-title">Tópicos Recebidos pelo Broker MQTT</div>
          <div class="muted" style="font-size:12px;margin-top:2px">Clique em qualquer campo descoberto para criar um widget pré-preenchido no Editor Modular.</div>
        </div>
        <div style="display:flex;gap:8px;flex-wrap:wrap;align-items:center">
          <input type="text" class="search-input" id="topicFilter" placeholder="Filtrar tópico ou payload...">
          <button type="button" class="btn btn-sm" id="btnRefreshTopics">Atualizar</button>
        </div>
      </div>
      <div class="topic-list" id="topicList">
        <div class="empty-state">Aguardando mensagens MQTT no broker local...</div>
      </div>
    </div>
  </section>
</div>

<div class="toast-wrap" id="toastWrap"></div>

<script>
(() => {
  'use strict';

  const state = {
    activeTab: 'dashboard',
    status: null,
    liveWidgets: [],
    draftLayout: {
      display: { title: 'Central IoT', gridCols: 2, gridRows: 2, pageRotateSeconds: 10, brightnessPct: 85, rotation: 0 },
      widgets: []
    },
    dirty: false,
    editingIndex: -1,
    topics: [],
    selectedWidgetId: null,
    selectedHours: 24,
    historyData: null,
    chartPointsMeta: [],
    brightnessTimer: null
  };

  const $ = (id) => document.getElementById(id);

  function escHtml(val) {
    return String(val ?? '')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#39;');
  }

  function safeHexColor(c) {
    return /^#[0-9a-fA-F]{6}$/.test(String(c || '')) ? c : '#38bdf8';
  }

  function formatAge(sec) {
    const s = Math.max(0, Number(sec) || 0);
    if (s < 60) return `há ${s}s`;
    const m = Math.floor(s / 60);
    if (m < 60) return `há ${m}m`;
    const h = Math.floor(m / 60);
    if (h < 24) return `há ${h}h ${m % 60}m`;
    const d = Math.floor(h / 24);
    return `há ${d}d ${h % 24}h`;
  }

  function formatUptime(sec) {
    const s = Math.max(0, Number(sec) || 0);
    const d = Math.floor(s / 86400);
    const h = Math.floor((s % 86400) / 3600);
    const m = Math.floor((s % 3600) / 60);
    if (d > 0) return `${d}d ${h}h`;
    if (h > 0) return `${h}h ${m}m`;
    return `${m}m ${s % 60}s`;
  }

  function parseAlertEnabled(w, kind) {
    const hasKey = kind === 'min' ? 'hasMinAlert' : 'hasMaxAlert';
    const valKey = kind === 'min' ? 'minAlert' : 'maxAlert';
    const rawVal = w[valKey];
    const hasNum = rawVal !== null && rawVal !== undefined && rawVal !== '' && Number.isFinite(Number(rawVal));
    if (typeof w[hasKey] === 'boolean') return w[hasKey] && hasNum;
    return hasNum;
  }

  function normalizeWidget(w, idx) {
    const hasMin = parseAlertEnabled(w, 'min');
    const hasMax = parseAlertEnabled(w, 'max');
    return {
      id: w.id || `w_${Date.now()}_${idx}`,
      title: String(w.title || 'Widget'),
      topic: String(w.topic || ''),
      jsonPath: String(w.jsonPath || ''),
      unit: String(w.unit || ''),
      colorHex: safeHexColor(w.colorHex),
      decimals: Math.min(4, Math.max(0, Number.isFinite(Number(w.decimals)) ? Number(w.decimals) : 2)),
      page: Math.max(0, Number.isFinite(Number(w.page)) ? Number(w.page) : 0),
      order: Number.isFinite(Number(w.order)) ? Number(w.order) : idx,
      showOnScreen: w.showOnScreen !== false,
      showOnWeb: w.showOnWeb !== false,
      hasMinAlert: hasMin,
      minAlert: hasMin ? Number(w.minAlert) : null,
      hasMaxAlert: hasMax,
      maxAlert: hasMax ? Number(w.maxAlert) : null
    };
  }

  function toast(msg, type = 'info') {
    const el = document.createElement('div');
    el.className = `toast ${type}`;
    el.textContent = msg;
    $('toastWrap').appendChild(el);
    setTimeout(() => { el.remove(); }, 3600);
  }

  async function apiFetch(url, options) {
    const res = await fetch(url, options);
    if (res.status === 401) {
      window.location.replace('/login');
      throw new Error('Sessão expirada');
    }
    const text = await res.text();
    let data = null;
    try { data = text ? JSON.parse(text) : null; } catch (_) {}
    if (!res.ok) {
      throw new Error((data && data.error) ? data.error : `Erro HTTP ${res.status}`);
    }
    return data;
  }

  /* Tabs */
  function switchTab(tabName) {
    state.activeTab = tabName;
    document.querySelectorAll('.tab-btn').forEach((btn) => {
      btn.classList.toggle('active', btn.dataset.tab === tabName);
    });
    document.querySelectorAll('.tab-panel').forEach((p) => {
      p.classList.toggle('active', p.id === `tab-${tabName}`);
    });
    if (tabName === 'topics') fetchTopics();
    if (tabName === 'dashboard') {
      fetchLiveWidgets();
      setTimeout(drawChart, 40);
    }
  }

  /* Status & Top Bar */
  async function fetchStatus() {
    try {
      const st = await apiFetch('/api/status');
      state.status = st;
      renderTopBar();
    } catch (_) {}
  }

  function renderTopBar() {
    const st = state.status;
    if (!st) return;

    const ip = (st.network && st.network.ipAddress) ? st.network.ipAddress : location.hostname || '--';
    const port = st.mqttPort || 1883;
    $('brokerAddr').textContent = `Broker: ${ip}:${port}`;
    $('brokerBadge').dataset.copy = `${ip}:${port}`;
    $('hubSub').textContent = `${st.board || 'JC4827W543'} • v${st.firmware || '1.0.0'}`;

    const sd = st.storage || {};
    if (sd.sdMounted) {
      $('sdDot').className = 'dot ok';
      $('sdText').textContent = `SD: ${sd.sdUsedMB ?? 0}/${sd.sdTotalMB ?? 0} MB (${sd.recordsWritten ?? 0} reg.)`;
    } else {
      $('sdDot').className = 'dot err';
      $('sdText').textContent = 'SD: Ausente';
    }

    const net = st.network || {};
    if (net.wifiConnected) {
      $('netDot').className = 'dot ok';
      const ntp = net.ntpSynced ? ' • NTP' : '';
      $('netText').textContent = `Wi-Fi: ${net.ssid || 'Conectado'} (${net.rssiDbm ?? 0} dBm)${ntp}`;
    } else if (net.apModeActive) {
      $('netDot').className = 'dot warn';
      $('netText').textContent = `Modo AP: ${net.ssid || 'Central-IoT'}`;
    } else {
      $('netDot').className = 'dot err';
      $('netText').textContent = 'Rede: Desconectado';
    }

    $('sysStats').textContent = `${st.totalMqttMessages ?? 0} msgs • Uptime ${formatUptime(st.uptimeSeconds)}`;
    $('topicsCount').textContent = String(st.trackedTopicCount ?? state.topics.length ?? 0);

    const screenOn = st.screenOn !== false;
    const powerBtn = $('btnScreenPower');
    if (powerBtn) {
      powerBtn.textContent = screenOn ? 'Tela: Ligada' : 'Tela: Desligada';
      powerBtn.className = `pill${screenOn ? ' active' : ''}`;
    }

    const totalPages = Math.max(1, Number(st.totalPages) || 1);
    const activePage = Math.max(0, Number(st.activePage) || 0);
    const pills = $('pagePills');
    pills.innerHTML = '';
    for (let p = 0; p < totalPages; p++) {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = `pill${p === activePage ? ' active' : ''}`;
      btn.textContent = `Pág ${p + 1}`;
      btn.addEventListener('click', () => setDisplayPage(p));
      pills.appendChild(btn);
    }
  }

  async function toggleDisplayPower() {
    const currentlyOn = !state.status || state.status.screenOn !== false;
    const nextOn = !currentlyOn;
    try {
      await apiFetch('/api/display/power', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ on: nextOn })
      });
      if (state.status) state.status.screenOn = nextOn;
      renderTopBar();
      toast(nextOn ? 'Tela física ligada' : 'Tela física desligada (broker continua ativo)', 'ok');
    } catch (err) {
      toast(`Erro ao alternar tela: ${err.message}`, 'err');
    }
  }

  async function setDisplayBrightness(pct) {
    try {
      await apiFetch('/api/display/brightness', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ brightnessPct: Number(pct) })
      });
    } catch (err) {
      toast(`Erro ao ajustar brilho: ${err.message}`, 'err');
    }
  }

  async function setDisplayPage(page) {
    try {
      await apiFetch('/api/display/page', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ page: Number(page) })
      });
      if (state.status) state.status.activePage = page;
      renderTopBar();
      toast(`Tela física alterada para Página ${page + 1}`, 'ok');
    } catch (err) {
      toast(`Erro ao trocar página: ${err.message}`, 'err');
    }
  }

  /* Live Dashboard */
  async function fetchLiveWidgets() {
    try {
      const data = await apiFetch('/api/widgets/live');
      if (data.display && data.display.title) {
        $('hubTitle').textContent = data.display.title;
        document.title = `${data.display.title} — Broker MQTT`;
      }
      if (state.status && Number.isFinite(Number(data.activePage))) {
        state.status.activePage = data.activePage;
        state.status.totalPages = data.totalPages || state.status.totalPages || 1;
        renderTopBar();
      }
      state.liveWidgets = Array.isArray(data.widgets) ? data.widgets : [];
      renderLiveCards();
      const now = new Date();
      $('lastUpdateText').textContent = `Atualizado às ${now.toLocaleTimeString('pt-BR')} (auto 5s)`;
    } catch (err) {
      $('lastUpdateText').textContent = `Erro na atualização: ${err.message}`;
    }
  }

  function renderLiveCards() {
    const grid = $('liveCardsGrid');
    const visible = state.liveWidgets.filter((w) => w.showOnWeb !== false);

    if (visible.length === 0) {
      grid.innerHTML = '<div class="empty-state">Nenhum widget visível na Web. Use a aba <strong>Editor Modular</strong> ou <strong>Tópicos MQTT</strong> para adicionar cards.</div>';
      return;
    }

    if (!state.selectedWidgetId || !visible.some((w) => w.id === state.selectedWidgetId)) {
      state.selectedWidgetId = visible[0].id;
      loadHistoryForSelected();
    }

    grid.innerHTML = '';
    visible.forEach((w) => {
      const hasMin = parseAlertEnabled(w, 'min');
      const hasMax = parseAlertEnabled(w, 'max');
      const minVal = hasMin ? Number(w.minAlert) : null;
      const maxVal = hasMax ? Number(w.maxAlert) : null;

      let alertClass = '';
      let alertTag = '';
      if (w.found && w.isNumeric) {
        const num = Number(w.numericValue);
        if (hasMax && num > maxVal) {
          alertClass = 'alert-high';
          alertTag = `<span class="mini-tag alert">ALTO &gt; ${maxVal}</span>`;
        } else if (hasMin && num < minVal) {
          alertClass = 'alert-low';
          alertTag = `<span class="mini-tag alert">BAIXO &lt; ${minVal}</span>`;
        }
      }

      let displayVal = '--';
      let isText = false;
      if (w.found) {
        if (w.isNumeric) {
          const dec = Math.min(4, Math.max(0, Number(w.decimals) || 0));
          displayVal = Number(w.numericValue).toFixed(dec);
        } else {
          displayVal = w.textValue || '--';
          isText = true;
        }
      }

      const ageBadge = !w.found
        ? '<span class="mini-tag stale">Sem dados</span>'
        : (w.isStale ? `<span class="mini-tag stale">Antigo (${formatAge(w.ageSeconds)})</span>` : `<span class="mini-tag">${formatAge(w.ageSeconds)}</span>`);

      const screenTag = w.showOnScreen !== false ? `<span class="mini-tag">Pág ${(Number(w.page) || 0) + 1}</span>` : '';
      const pathLabel = w.jsonPath ? `${w.topic} → ${w.jsonPath}` : (w.topic || 'sem tópico');

      const card = document.createElement('div');
      card.className = `metric-card ${alertClass}${w.isStale ? ' stale' : ''}${w.id === state.selectedWidgetId ? ' selected' : ''}`;
      card.style.setProperty('--card-accent', safeHexColor(w.colorHex));
      card.innerHTML = `
        <div class="mc-top">
          <div class="mc-title">${escHtml(w.title || 'Widget')}</div>
          <div class="mc-tags">${alertTag}${screenTag}${ageBadge}</div>
        </div>
        <div class="mc-value-row">
          <div class="mc-value${isText ? ' text-val' : ''}">${escHtml(displayVal)}</div>
          ${w.unit ? `<div class="mc-unit">${escHtml(w.unit)}</div>` : ''}
        </div>
        <div class="mc-foot">
          <span class="mc-topic" title="${escHtml(pathLabel)}">${escHtml(pathLabel)}</span>
          <span style="flex-shrink:0;color:var(--accent)">Histórico ↗</span>
        </div>`;
      card.addEventListener('click', () => {
        state.selectedWidgetId = w.id;
        renderLiveCards();
        loadHistoryForSelected();
        $('historyPanel').scrollIntoView({ behavior: 'smooth', block: 'nearest' });
      });
      grid.appendChild(card);
    });
  }

  /* History & Canvas Chart */
  function getSelectedWidget() {
    return state.liveWidgets.find((w) => w.id === state.selectedWidgetId) || null;
  }

  async function loadHistoryForSelected() {
    const w = getSelectedWidget();
    if (!w || !w.topic) {
      $('histWidgetTitle').textContent = 'Selecione um card acima';
      $('histWidgetSub').textContent = 'Clique em qualquer card para visualizar o histórico gravado.';
      $('btnExportCsv').disabled = true;
      state.historyData = null;
      drawChart();
      return;
    }

    $('histWidgetTitle').textContent = w.title || w.topic;
    $('histWidgetSub').textContent = w.jsonPath ? `${w.topic} • campo: ${w.jsonPath}` : `${w.topic} • valor bruto`;
    $('btnExportCsv').disabled = false;
    $('chartEmpty').style.display = 'grid';
    $('chartEmpty').textContent = 'Carregando histórico do Cartão SD...';

    const params = new URLSearchParams({
      topic: w.topic,
      field: w.jsonPath || '',
      hours: String(state.selectedHours),
      limit: '220'
    });

    try {
      const data = await apiFetch(`/api/history?${params.toString()}`);
      state.historyData = { widget: w, points: Array.isArray(data.points) ? data.points : [] };
      updateHistoryStats();
      drawChart();
    } catch (err) {
      state.historyData = { widget: w, points: [] };
      updateHistoryStats();
      $('chartEmpty').style.display = 'grid';
      $('chartEmpty').textContent = `Erro ao carregar histórico: ${err.message}`;
    }
  }

  function updateHistoryStats() {
    const hd = state.historyData;
    const pts = hd ? hd.points : [];
    const unit = (hd && hd.widget && hd.widget.unit) ? ` ${hd.widget.unit}` : '';
    const dec = (hd && hd.widget) ? Math.min(4, Math.max(0, Number(hd.widget.decimals) || 0)) : 2;

    $('statCount').textContent = String(pts.length);
    if (pts.length === 0) {
      $('statMin').textContent = '--';
      $('statAvg').textContent = '--';
      $('statMax').textContent = '--';
      return;
    }

    let min = Infinity, max = -Infinity, sum = 0;
    for (const p of pts) {
      const v = Number(p.v);
      if (v < min) min = v;
      if (v > max) max = v;
      sum += v;
    }
    const avg = sum / pts.length;
    $('statMin').textContent = `${min.toFixed(dec)}${unit}`;
    $('statAvg').textContent = `${avg.toFixed(dec)}${unit}`;
    $('statMax').textContent = `${max.toFixed(dec)}${unit}`;
  }

  function formatTimestamp(ts, longRange) {
    const n = Number(ts) || 0;
    if (n < 1000000000) return `${n}s`;
    const d = new Date(n * 1000);
    const pad = (x) => String(x).padStart(2, '0');
    if (longRange) {
      return `${pad(d.getDate())}/${pad(d.getMonth() + 1)} ${pad(d.getHours())}:${pad(d.getMinutes())}`;
    }
    return `${pad(d.getHours())}:${pad(d.getMinutes())}`;
  }

  function drawChart(hoverIdx = -1) {
    const canvas = $('historyCanvas');
    const wrap = $('chartWrap');
    const emptyEl = $('chartEmpty');
    const rect = wrap.getBoundingClientRect();
    if (rect.width < 10 || rect.height < 10) return;

    const dpr = window.devicePixelRatio || 1;
    canvas.width = Math.round(rect.width * dpr);
    canvas.height = Math.round(rect.height * dpr);
    const ctx = canvas.getContext('2d');
    ctx.scale(dpr, dpr);
    ctx.clearRect(0, 0, rect.width, rect.height);

    const hd = state.historyData;
    const pts = hd ? hd.points : [];
    state.chartPointsMeta = [];

    if (!hd || pts.length === 0) {
      emptyEl.style.display = 'grid';
      emptyEl.textContent = hd ? 'Nenhum registro histórico no Cartão SD para este período.' : 'Selecione um widget para carregar o gráfico histórico do Cartão SD.';
      return;
    }
    emptyEl.style.display = 'none';

    const w = hd.widget;
    const accent = safeHexColor(w.colorHex);
    const dec = Math.min(4, Math.max(0, Number(w.decimals) || 0));
    const pad = { top: 20, right: 18, bottom: 34, left: 58 };
    const cw = rect.width - pad.left - pad.right;
    const ch = rect.height - pad.top - pad.bottom;

    let minV = Infinity, maxV = -Infinity;
    let minT = pts[0].ts, maxT = pts[pts.length - 1].ts;
    for (const p of pts) {
      if (p.v < minV) minV = p.v;
      if (p.v > maxV) maxV = p.v;
      if (p.ts < minT) minT = p.ts;
      if (p.ts > maxT) maxT = p.ts;
    }

    const hasMin = parseAlertEnabled(w, 'min');
    const hasMax = parseAlertEnabled(w, 'max');
    if (hasMin) { minV = Math.min(minV, Number(w.minAlert)); maxV = Math.max(maxV, Number(w.minAlert)); }
    if (hasMax) { minV = Math.min(minV, Number(w.maxAlert)); maxV = Math.max(maxV, Number(w.maxAlert)); }

    const spanV = maxV - minV;
    const marginV = spanV === 0 ? Math.max(1, Math.abs(maxV) * 0.1) : spanV * 0.12;
    const yMin = minV - marginV;
    const yMax = maxV + marginV;
    const tSpan = Math.max(1, maxT - minT);

    const xOf = (ts, i) => (pts.length === 1 ? pad.left + cw / 2 : (maxT === minT ? pad.left + (i / (pts.length - 1)) * cw : pad.left + ((ts - minT) / tSpan) * cw));
    const yOf = (v) => pad.top + ch - ((v - yMin) / (yMax - yMin)) * ch;

    // Grid lines & Y labels
    ctx.strokeStyle = 'rgba(51,74,112,0.45)';
    ctx.lineWidth = 1;
    ctx.fillStyle = '#8fa3bf';
    ctx.font = '11px ui-monospace,monospace';
    ctx.textAlign = 'right';
    ctx.textBaseline = 'middle';

    const ySteps = 4;
    for (let i = 0; i <= ySteps; i++) {
      const val = yMin + ((yMax - yMin) * i) / ySteps;
      const y = yOf(val);
      ctx.beginPath();
      ctx.moveTo(pad.left, y);
      ctx.lineTo(rect.width - pad.right, y);
      ctx.stroke();
      ctx.fillText(val.toFixed(dec), pad.left - 8, y);
    }

    // X labels
    const longRange = state.selectedHours === 0 || state.selectedHours > 24 || (maxT - minT) > 86400;
    ctx.textAlign = 'center';
    ctx.textBaseline = 'top';
    const xTicks = Math.min(5, pts.length);
    for (let i = 0; i < xTicks; i++) {
      const idx = xTicks === 1 ? 0 : Math.round((i * (pts.length - 1)) / (xTicks - 1));
      const x = xOf(pts[idx].ts, idx);
      ctx.fillText(formatTimestamp(pts[idx].ts, longRange), x, rect.height - pad.bottom + 10);
    }

    // Alert threshold dashed lines
    const drawThreshold = (val, label) => {
      const y = yOf(val);
      ctx.save();
      ctx.strokeStyle = 'rgba(239,68,68,0.65)';
      ctx.setLineDash([5, 4]);
      ctx.lineWidth = 1.2;
      ctx.beginPath();
      ctx.moveTo(pad.left, y);
      ctx.lineTo(rect.width - pad.right, y);
      ctx.stroke();
      ctx.fillStyle = '#fca5a5';
      ctx.textAlign = 'left';
      ctx.textBaseline = 'bottom';
      ctx.fillText(label, pad.left + 6, y - 3);
      ctx.restore();
    };
    if (hasMin) drawThreshold(Number(w.minAlert), `Mín ${w.minAlert}`);
    if (hasMax) drawThreshold(Number(w.maxAlert), `Máx ${w.maxAlert}`);

    // Compute pixel coordinates
    const coords = pts.map((p, i) => ({ x: xOf(p.ts, i), y: yOf(p.v), ts: p.ts, v: p.v }));
    state.chartPointsMeta = coords;

    // Area gradient
    const grad = ctx.createLinearGradient(0, pad.top, 0, pad.top + ch);
    grad.addColorStop(0, `${accent}44`);
    grad.addColorStop(1, `${accent}03`);
    ctx.beginPath();
    coords.forEach((c, i) => (i === 0 ? ctx.moveTo(c.x, c.y) : ctx.lineTo(c.x, c.y)));
    ctx.lineTo(coords[coords.length - 1].x, pad.top + ch);
    ctx.lineTo(coords[0].x, pad.top + ch);
    ctx.closePath();
    ctx.fillStyle = grad;
    ctx.fill();

    // Line stroke
    ctx.beginPath();
    coords.forEach((c, i) => (i === 0 ? ctx.moveTo(c.x, c.y) : ctx.lineTo(c.x, c.y)));
    ctx.strokeStyle = accent;
    ctx.lineWidth = 2.2;
    ctx.lineJoin = 'round';
    ctx.stroke();

    // Dots if few points
    if (coords.length <= 45) {
      ctx.fillStyle = accent;
      for (const c of coords) {
        ctx.beginPath();
        ctx.arc(c.x, c.y, 2.6, 0, Math.PI * 2);
        ctx.fill();
      }
    }

    // Hover crosshair
    if (hoverIdx >= 0 && hoverIdx < coords.length) {
      const c = coords[hoverIdx];
      ctx.save();
      ctx.strokeStyle = 'rgba(226,232,240,0.45)';
      ctx.setLineDash([3, 3]);
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(c.x, pad.top);
      ctx.lineTo(c.x, pad.top + ch);
      ctx.stroke();
      ctx.restore();

      ctx.beginPath();
      ctx.arc(c.x, c.y, 5, 0, Math.PI * 2);
      ctx.fillStyle = '#090f1d';
      ctx.fill();
      ctx.lineWidth = 2.5;
      ctx.strokeStyle = accent;
      ctx.stroke();
    }
  }

  function handleChartPointer(evt) {
    const coords = state.chartPointsMeta;
    const tip = $('chartTooltip');
    if (!coords || coords.length === 0 || !state.historyData) {
      tip.style.display = 'none';
      return;
    }
    const rect = $('chartWrap').getBoundingClientRect();
    const clientX = evt.touches ? evt.touches[0].clientX : evt.clientX;
    const mx = clientX - rect.left;

    let bestIdx = 0;
    let bestDist = Infinity;
    for (let i = 0; i < coords.length; i++) {
      const d = Math.abs(coords[i].x - mx);
      if (d < bestDist) { bestDist = d; bestIdx = i; }
    }

    drawChart(bestIdx);
    const c = coords[bestIdx];
    const w = state.historyData.widget;
    const dec = Math.min(4, Math.max(0, Number(w.decimals) || 0));
    const unit = w.unit ? ` ${w.unit}` : '';
    const dtStr = c.ts >= 1000000000
      ? new Date(c.ts * 1000).toLocaleString('pt-BR')
      : `t = ${c.ts}s`;

    tip.innerHTML = `<div class="mono" style="font-weight:700;color:#fff">${escHtml(Number(c.v).toFixed(dec) + unit)}</div><div class="muted" style="font-size:11px">${escHtml(dtStr)}</div>`;
    tip.style.display = 'block';

    const tipW = tip.offsetWidth || 130;
    const left = Math.min(rect.width - tipW - 8, Math.max(8, c.x + 12 > rect.width - tipW ? c.x - tipW - 12 : c.x + 12));
    const top = Math.max(8, c.y - 46);
    tip.style.left = `${left}px`;
    tip.style.top = `${top}px`;
  }

  /* Layout Editor */
  async function loadLayoutForEditor(showFeedback = false) {
    try {
      const data = await apiFetch('/api/layout');
      const d = data.display || {};
      state.draftLayout = {
        display: {
          title: String(d.title || 'Central IoT'),
          gridCols: Math.min(3, Math.max(1, Number(d.gridCols) || 2)),
          gridRows: Math.min(2, Math.max(1, Number(d.gridRows) || 2)),
          pageRotateSeconds: Math.max(0, Number.isFinite(Number(d.pageRotateSeconds)) ? Number(d.pageRotateSeconds) : 10),
          brightnessPct: Math.min(100, Math.max(5, Number(d.brightnessPct) || 85)),
          rotation: Number(d.rotation) === 2 ? 2 : 0
        },
        widgets: Array.isArray(data.widgets) ? data.widgets.map(normalizeWidget) : []
      };
      setDirty(false);
      syncEditorDisplayInputs();
      renderEditorWidgets();
      if (showFeedback) toast('Layout recarregado do dispositivo.', 'info');
    } catch (err) {
      toast(`Erro ao carregar layout: ${err.message}`, 'err');
    }
  }

  function setDirty(flag) {
    state.dirty = flag;
    $('unsavedBadge').classList.toggle('show', flag);
  }

  function syncEditorDisplayInputs() {
    const d = state.draftLayout.display;
    $('cfgTitle').value = d.title;
    $('cfgCols').value = String(d.gridCols);
    $('cfgRows').value = String(d.gridRows);
    $('cfgRotate').value = String(d.pageRotateSeconds);
    $('cfgBrightness').value = String(d.brightnessPct);
    $('cfgRotation').value = String(d.rotation);
    $('cfgTheme').value = d.theme || 'dark_hc';
    const g = (d.gamma !== undefined && d.gamma !== null) ? Number(d.gamma) : 1.8;
    $('cfgGamma').value = g.toFixed(1);
    $('cfgGammaVal').textContent = g.toFixed(1);
    $('cfgInvert').checked = Boolean(d.invertColors);
    $('quickBrightness').value = String(d.brightnessPct);
    $('quickBrightnessVal').textContent = `${d.brightnessPct}%`;
    renderScreenPreview();
  }

  function readEditorDisplayInputs() {
    const d = state.draftLayout.display;
    d.title = $('cfgTitle').value.trim() || 'Central IoT';
    d.gridCols = Math.min(3, Math.max(1, Number($('cfgCols').value) || 2));
    d.gridRows = Math.min(2, Math.max(1, Number($('cfgRows').value) || 2));
    d.pageRotateSeconds = Math.max(0, Math.min(3600, Number($('cfgRotate').value) || 0));
    d.brightnessPct = Math.min(100, Math.max(5, Number($('cfgBrightness').value) || 85));
    d.rotation = Number($('cfgRotation').value) === 2 ? 2 : 0;
    d.theme = $('cfgTheme').value || 'dark_hc';
    const gVal = Number($('cfgGamma').value);
    d.gamma = Number.isFinite(gVal) ? Math.min(2.6, Math.max(1.0, Math.round(gVal * 10) / 10)) : 1.8;
    $('cfgGammaVal').textContent = d.gamma.toFixed(1);
    d.invertColors = $('cfgInvert').checked;
    renderScreenPreview();
  }

  function renderScreenPreview() {
    const d = state.draftLayout.display;
    $('spTitle').textContent = d.title;
    const slots = d.gridCols * d.gridRows;
    $('spSlots').textContent = String(slots);
    const grid = $('spGrid');
    grid.style.gridTemplateColumns = `repeat(${d.gridCols}, 1fr)`;
    grid.style.gridTemplateRows = `repeat(${d.gridRows}, 1fr)`;
    const page0Widgets = state.draftLayout.widgets.filter((w) => w.showOnScreen && (Number(w.page) || 0) === 0);
    grid.innerHTML = '';
    for (let i = 0; i < slots; i++) {
      const cell = document.createElement('div');
      cell.className = 'sp-cell';
      if (page0Widgets[i]) {
        cell.style.borderLeft = `3px solid ${safeHexColor(page0Widgets[i].colorHex)}`;
        cell.textContent = page0Widgets[i].title.slice(0, 12);
      } else {
        cell.style.opacity = '0.45';
        cell.textContent = `Slot ${i + 1}`;
      }
      grid.appendChild(cell);
    }
  }

  function renderEditorWidgets() {
    const list = $('editorWidgetList');
    const widgets = state.draftLayout.widgets;
    $('editorWidgetCount').textContent = String(widgets.length);
    renderScreenPreview();

    if (widgets.length === 0) {
      list.innerHTML = '<div class="empty-state">Nenhum widget configurado. Clique em <strong>+ Novo Widget</strong> ou descubra campos na aba <strong>Tópicos MQTT</strong>.</div>';
      return;
    }

    list.innerHTML = '';
    widgets.forEach((w, idx) => {
      const alerts = [];
      if (w.hasMinAlert) alerts.push(`mín ${w.minAlert}`);
      if (w.hasMaxAlert) alerts.push(`máx ${w.maxAlert}`);

      const row = document.createElement('div');
      row.className = 'w-row';
      row.innerHTML = `
        <div class="w-row-main">
          <div class="w-color" style="background:${safeHexColor(w.colorHex)}"></div>
          <div class="w-meta">
            <div class="w-name">
              <span>${escHtml(w.title)}</span>
              ${w.unit ? `<span class="mini-tag">${escHtml(w.unit)}</span>` : ''}
              <span class="mini-tag">Pág ${w.page + 1}</span>
              ${w.showOnScreen ? '<span class="mini-tag">Tela</span>' : ''}
              ${w.showOnWeb ? '<span class="mini-tag">Web</span>' : ''}
              ${alerts.length ? `<span class="mini-tag alert">Alerta: ${escHtml(alerts.join(' / '))}</span>` : ''}
            </div>
            <div class="w-path">${escHtml(w.topic)}${w.jsonPath ? ` → ${escHtml(w.jsonPath)}` : ' (bruto)'}</div>
          </div>
        </div>
        <div class="w-actions">
          <button type="button" class="btn btn-sm" data-act="up" ${idx === 0 ? 'disabled' : ''} title="Mover para cima">▲</button>
          <button type="button" class="btn btn-sm" data-act="down" ${idx === widgets.length - 1 ? 'disabled' : ''} title="Mover para baixo">▼</button>
          <button type="button" class="btn btn-sm" data-act="edit">Editar</button>
          <button type="button" class="btn btn-sm btn-danger" data-act="del">Excluir</button>
        </div>`;

      row.querySelector('[data-act="up"]').addEventListener('click', () => moveWidget(idx, -1));
      row.querySelector('[data-act="down"]').addEventListener('click', () => moveWidget(idx, 1));
      row.querySelector('[data-act="edit"]').addEventListener('click', () => openWidgetForm(idx));
      row.querySelector('[data-act="del"]').addEventListener('click', () => deleteWidget(idx));
      list.appendChild(row);
    });
  }

  function moveWidget(idx, dir) {
    const arr = state.draftLayout.widgets;
    const target = idx + dir;
    if (target < 0 || target >= arr.length) return;
    const tmp = arr[idx];
    arr[idx] = arr[target];
    arr[target] = tmp;
    arr.forEach((w, i) => { w.order = i; });
    setDirty(true);
    renderEditorWidgets();
  }

  function deleteWidget(idx) {
    state.draftLayout.widgets.splice(idx, 1);
    state.draftLayout.widgets.forEach((w, i) => { w.order = i; });
    if (state.editingIndex === idx) closeWidgetForm();
    setDirty(true);
    renderEditorWidgets();
  }

  function openWidgetForm(idx, prefill = null) {
    state.editingIndex = idx;
    const box = $('widgetFormBox');
    box.style.display = 'block';

    if (idx >= 0) {
      const w = state.draftLayout.widgets[idx];
      $('wfHeading').textContent = `Editar Widget — ${w.title}`;
      $('wfTitle').value = w.title;
      $('wfTopic').value = w.topic;
      $('wfJsonPath').value = w.jsonPath;
      $('wfUnit').value = w.unit;
      $('wfDecimals').value = String(w.decimals);
      $('wfPage').value = String(w.page);
      $('wfColor').value = safeHexColor(w.colorHex);
      $('wfShowScreen').checked = w.showOnScreen;
      $('wfShowWeb').checked = w.showOnWeb;
      $('wfMinAlert').value = w.hasMinAlert ? String(w.minAlert) : '';
      $('wfMaxAlert').value = w.hasMaxAlert ? String(w.maxAlert) : '';
    } else {
      $('wfHeading').textContent = 'Novo Widget';
      $('wfTitle').value = (prefill && prefill.title) || '';
      $('wfTopic').value = (prefill && prefill.topic) || '';
      $('wfJsonPath').value = (prefill && prefill.jsonPath) || '';
      $('wfUnit').value = (prefill && prefill.unit) || '';
      $('wfDecimals').value = '2';
      $('wfPage').value = '0';
      $('wfColor').value = '#38bdf8';
      $('wfShowScreen').checked = true;
      $('wfShowWeb').checked = true;
      $('wfMinAlert').value = '';
      $('wfMaxAlert').value = '';
    }

    box.scrollIntoView({ behavior: 'smooth', block: 'nearest' });
    $('wfTitle').focus();
  }

  function closeWidgetForm() {
    state.editingIndex = -1;
    $('widgetFormBox').style.display = 'none';
  }

  function applyWidgetForm() {
    const title = $('wfTitle').value.trim();
    const topic = $('wfTopic').value.trim();
    if (!title) { toast('Informe o título do widget.', 'warn'); $('wfTitle').focus(); return; }
    if (!topic) { toast('Informe o tópico MQTT.', 'warn'); $('wfTopic').focus(); return; }

    const minStr = $('wfMinAlert').value.trim();
    const maxStr = $('wfMaxAlert').value.trim();
    const hasMin = minStr !== '' && Number.isFinite(Number(minStr));
    const hasMax = maxStr !== '' && Number.isFinite(Number(maxStr));
    if (hasMin && hasMax && Number(minStr) > Number(maxStr)) {
      toast('O alerta mínimo não pode ser maior que o alerta máximo.', 'warn');
      return;
    }

    const existingId = state.editingIndex >= 0 ? state.draftLayout.widgets[state.editingIndex].id : `w_${Date.now()}_${Math.floor(Math.random() * 1000)}`;
    const widget = {
      id: existingId,
      title,
      topic,
      jsonPath: $('wfJsonPath').value.trim(),
      unit: $('wfUnit').value.trim(),
      colorHex: safeHexColor($('wfColor').value),
      decimals: Math.min(4, Math.max(0, Number($('wfDecimals').value) || 0)),
      page: Math.max(0, Math.min(15, Number($('wfPage').value) || 0)),
      order: state.editingIndex >= 0 ? state.editingIndex : state.draftLayout.widgets.length,
      showOnScreen: $('wfShowScreen').checked,
      showOnWeb: $('wfShowWeb').checked,
      hasMinAlert: hasMin,
      minAlert: hasMin ? Number(minStr) : null,
      hasMaxAlert: hasMax,
      maxAlert: hasMax ? Number(maxStr) : null
    };

    if (state.editingIndex >= 0) {
      state.draftLayout.widgets[state.editingIndex] = widget;
    } else {
      state.draftLayout.widgets.push(widget);
    }
    state.draftLayout.widgets.forEach((w, i) => { w.order = i; });
    closeWidgetForm();
    setDirty(true);
    renderEditorWidgets();
    toast('Widget atualizado no rascunho. Clique em "Salvar e Aplicar Agora" para gravar.', 'info');
  }

  async function saveLayoutNow() {
    readEditorDisplayInputs();
    state.draftLayout.widgets.forEach((w, i) => { w.order = i; });

    const btn = $('btnSaveLayout');
    btn.disabled = true;
    try {
      const saved = await apiFetch('/api/layout', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(state.draftLayout)
      });
      if (saved && saved.display) {
        state.draftLayout = {
          display: saved.display,
          widgets: Array.isArray(saved.widgets) ? saved.widgets.map(normalizeWidget) : []
        };
        syncEditorDisplayInputs();
        renderEditorWidgets();
      }
      setDirty(false);
      toast('Layout salvo e aplicado na tela 480×272 e no painel Web!', 'ok');
      await Promise.all([fetchStatus(), fetchLiveWidgets()]);
    } catch (err) {
      toast(`Erro ao salvar layout: ${err.message}`, 'err');
    } finally {
      btn.disabled = false;
    }
  }

  /* Topics Discovery */
  async function fetchTopics() {
    try {
      const data = await apiFetch('/api/topics');
      state.topics = Array.isArray(data.topics) ? data.topics : [];
      $('topicsCount').textContent = String(state.topics.length);
      renderTopics();
    } catch (err) {
      toast(`Erro ao listar tópicos: ${err.message}`, 'err');
    }
  }

  function guessUnit(field) {
    const f = String(field || '').toLowerCase();
    if (f.includes('temp') || f.endsWith('_c')) return '°C';
    if (f.includes('humid') || f.includes('umid') || f.endsWith('_pct')) return '%';
    if (f.includes('volt') || f.endsWith('_v')) return 'V';
    if (f.includes('curr') || f.endsWith('_a')) return 'A';
    if (f.includes('watt') || f.endsWith('_w')) return 'W';
    if (f.includes('ppm') || f.includes('co2')) return 'ppm';
    if (f.includes('hpa') || f.includes('press')) return 'hPa';
    if (f.includes('rssi') || f.includes('dbm')) return 'dBm';
    return '';
  }

  function guessTitle(topic, field) {
    const src = field ? field.split('.').pop() : topic.split('/').filter(Boolean).pop();
    if (!src) return 'Novo Sensor';
    return src.replace(/[_-]+/g, ' ').replace(/\b\w/g, (c) => c.toUpperCase()).slice(0, 28);
  }

  function createWidgetFromTopic(topic, field) {
    switchTab('editor');
    openWidgetForm(-1, {
      title: guessTitle(topic, field),
      topic,
      jsonPath: field,
      unit: guessUnit(field)
    });
  }

  function renderTopics() {
    const container = $('topicList');
    const q = $('topicFilter').value.trim().toLowerCase();
    const list = state.topics.filter((t) => {
      if (!q) return true;
      return (t.topic || '').toLowerCase().includes(q) || (t.rawPayload || '').toLowerCase().includes(q);
    });

    if (list.length === 0) {
      container.innerHTML = `<div class="empty-state">${state.topics.length === 0 ? 'Nenhum tópico MQTT recebido ainda. Publique uma mensagem no broker para descoberta automática.' : 'Nenhum tópico corresponde ao filtro.'}</div>`;
      return;
    }

    container.innerHTML = '';
    list.forEach((t) => {
      const card = document.createElement('div');
      card.className = 'topic-card';
      const fields = Array.isArray(t.discoveredFields) ? t.discoveredFields : [];

      card.innerHTML = `
        <div class="topic-head">
          <div class="topic-name">${escHtml(t.topic)}</div>
          <div class="mc-tags">
            <span class="mini-tag">${Number(t.messageCount) || 0} msgs</span>
            <span class="mini-tag">${formatAge(t.ageSeconds)}</span>
          </div>
        </div>
        <div class="topic-payload">${escHtml(t.rawPayload || '(vazio)')}</div>
        <div class="chips"></div>`;

      const chipsEl = card.querySelector('.chips');
      fields.forEach((f) => {
        const chip = document.createElement('button');
        chip.type = 'button';
        chip.className = 'chip';
        chip.textContent = `+ ${f}`;
        chip.title = `Criar widget para ${t.topic} → ${f}`;
        chip.addEventListener('click', () => createWidgetFromTopic(t.topic, f));
        chipsEl.appendChild(chip);
      });

      const rawChip = document.createElement('button');
      rawChip.type = 'button';
      rawChip.className = 'chip raw-chip';
      rawChip.textContent = '+ Valor bruto';
      rawChip.title = `Criar widget usando payload bruto de ${t.topic}`;
      rawChip.addEventListener('click', () => createWidgetFromTopic(t.topic, ''));
      chipsEl.appendChild(rawChip);

      container.appendChild(card);
    });
  }

  /* Event Bindings */
  function bindEvents() {
    document.querySelectorAll('.tab-btn').forEach((btn) => {
      btn.addEventListener('click', () => switchTab(btn.dataset.tab));
    });

    $('brokerBadge').addEventListener('click', async () => {
      const addr = $('brokerBadge').dataset.copy || '';
      if (!addr) return;
      try {
        await navigator.clipboard.writeText(addr);
        toast(`Endereço do broker copiado: ${addr}`, 'ok');
      } catch (_) {
        toast(`Broker MQTT: ${addr}`, 'info');
      }
    });

    $('btnLogout').addEventListener('click', async () => {
      try {
        await fetch('/api/logout', { method: 'POST' });
      } catch (_) {}
      window.location.replace('/login');
    });

    $('btnScreenPower').addEventListener('click', toggleDisplayPower);

    $('quickBrightness').addEventListener('input', (e) => {
      const val = e.target.value;
      $('quickBrightnessVal').textContent = `${val}%`;
      clearTimeout(state.brightnessTimer);
      state.brightnessTimer = setTimeout(() => setDisplayBrightness(val), 180);
    });

    $('btnRefreshLive').addEventListener('click', () => {
      fetchStatus();
      fetchLiveWidgets();
      loadHistoryForSelected();
    });

    $('periodPills').querySelectorAll('.pill').forEach((btn) => {
      btn.addEventListener('click', () => {
        $('periodPills').querySelectorAll('.pill').forEach((b) => b.classList.remove('active'));
        btn.classList.add('active');
        state.selectedHours = Number(btn.dataset.hours);
        loadHistoryForSelected();
      });
    });

    $('btnExportCsv').addEventListener('click', () => {
      const w = getSelectedWidget();
      if (!w || !w.topic) return;
      const params = new URLSearchParams({
        topic: w.topic,
        field: w.jsonPath || '',
        hours: String(state.selectedHours)
      });
      window.location.href = `/api/export.csv?${params.toString()}`;
    });

    const wrap = $('chartWrap');
    wrap.addEventListener('mousemove', handleChartPointer);
    wrap.addEventListener('touchmove', handleChartPointer, { passive: true });
    wrap.addEventListener('mouseleave', () => {
      $('chartTooltip').style.display = 'none';
      drawChart(-1);
    });
    window.addEventListener('resize', () => drawChart(-1));

    ['cfgTitle', 'cfgCols', 'cfgRows', 'cfgRotate', 'cfgBrightness', 'cfgRotation', 'cfgTheme', 'cfgGamma', 'cfgInvert'].forEach((id) => {
      $(id).addEventListener('input', () => {
        readEditorDisplayInputs();
        setDirty(true);
      });
      $(id).addEventListener('change', () => {
        readEditorDisplayInputs();
        setDirty(true);
      });
    });

    document.querySelectorAll('.swatch').forEach((sw) => {
      sw.addEventListener('click', () => { $('wfColor').value = sw.dataset.color; });
    });

    $('btnNewWidget').addEventListener('click', () => openWidgetForm(-1));
    $('btnApplyWidget').addEventListener('click', applyWidgetForm);
    $('btnCancelWidget').addEventListener('click', closeWidgetForm);
    $('btnCancelWidget2').addEventListener('click', closeWidgetForm);
    $('btnSaveLayout').addEventListener('click', saveLayoutNow);
    $('btnReloadLayout').addEventListener('click', () => loadLayoutForEditor(true));

    $('btnRefreshTopics').addEventListener('click', fetchTopics);
    $('topicFilter').addEventListener('input', renderTopics);
  }

  /* Init */
  async function init() {
    bindEvents();
    await Promise.all([fetchStatus(), loadLayoutForEditor(false), fetchLiveWidgets(), fetchTopics()]);

    setInterval(() => {
      fetchStatus();
      if (state.activeTab === 'dashboard') fetchLiveWidgets();
      if (state.activeTab === 'topics') fetchTopics();
    }, 5000);
  }

  init();
})();
</script>
</body>
</html>
)rawliteral";

inline const char LOGIN_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Central IoT — Login</title>
<style>
:root{
  --bg:#090f1d;--bg2:#0f172a;--card:#131f33;
  --border:#22324d;--border-hi:#334a70;--text:#e6edf7;--muted:#8fa3bf;
  --accent:#38bdf8;--err:#ef4444;--radius:12px;
  --sans:system-ui,-apple-system,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;
}
*{box-sizing:border-box;margin:0;padding:0}
body{
  background:radial-gradient(circle at top right,#112240 0%,var(--bg) 55%);
  color:var(--text);font-family:var(--sans);font-size:14px;line-height:1.45;
  min-height:100vh;display:grid;place-items:center;padding:16px;
}
.card{
  width:100%;max-width:380px;background:rgba(15,23,42,.94);
  border:1px solid var(--border);border-radius:var(--radius);
  padding:26px 24px 24px;box-shadow:0 18px 42px rgba(0,0,0,.45);
}
.head{display:flex;align-items:center;gap:12px;margin-bottom:20px}
.logo{
  width:40px;height:40px;border-radius:10px;
  background:linear-gradient(135deg,#0284c7,#22d3ee);
  display:grid;place-items:center;font-weight:800;font-size:16px;
  color:#04111f;flex-shrink:0;box-shadow:0 0 18px rgba(56,189,248,.28);
}
.head h1{font-size:18px;font-weight:700;letter-spacing:-.01em}
.head p{font-size:12px;color:var(--muted);margin-top:2px}
.error-banner{
  display:none;margin-bottom:14px;padding:10px 12px;border-radius:9px;
  background:rgba(239,68,68,.14);border:1px solid rgba(239,68,68,.48);
  color:#fecaca;font-size:13px;
}
.error-banner.show{display:block}
.field{display:flex;flex-direction:column;gap:6px;margin-bottom:14px}
.field label{font-size:12px;color:var(--muted);font-weight:600}
.field input{
  width:100%;background:#0a1222;border:1px solid var(--border-hi);
  border-radius:9px;padding:10px 12px;color:var(--text);
  font-family:inherit;font-size:14px;outline:none;transition:border-color .15s;
}
.field input:focus{border-color:var(--accent)}
.btn{
  width:100%;margin-top:4px;padding:11px 14px;border-radius:9px;
  border:1px solid #38bdf8;background:linear-gradient(135deg,#0284c7,#0ea5e9);
  color:#fff;font-family:inherit;font-size:14px;font-weight:600;
  cursor:pointer;transition:filter .15s,border-color .15s;
}
.btn:hover{filter:brightness(1.08);border-color:#7dd3fc}
.btn:disabled{opacity:.6;cursor:not-allowed}
</style>
</head>
<body>
<main class="card">
  <div class="head">
    <div class="logo">IoT</div>
    <div>
      <h1>Central IoT — Login</h1>
      <p>Acesse o painel e o broker MQTT local</p>
    </div>
  </div>
  <div id="errorBanner" class="error-banner" role="alert"></div>
  <form id="loginForm">
    <div class="field">
      <label for="username">Usuário</label>
      <input type="text" id="username" name="username" autocomplete="username" required autofocus>
    </div>
    <div class="field">
      <label for="password">Senha</label>
      <input type="password" id="password" name="password" autocomplete="current-password" required>
    </div>
    <button type="submit" class="btn" id="btnSubmit">Entrar</button>
  </form>
</main>
<script>
(() => {
  'use strict';
  const form = document.getElementById('loginForm');
  const userInput = document.getElementById('username');
  const passInput = document.getElementById('password');
  const btn = document.getElementById('btnSubmit');
  const errBox = document.getElementById('errorBanner');

  function showError(msg) {
    errBox.textContent = msg;
    errBox.classList.add('show');
  }

  form.addEventListener('submit', async (e) => {
    e.preventDefault();
    errBox.classList.remove('show');
    btn.disabled = true;
    btn.textContent = 'Entrando...';

    try {
      const res = await fetch('/api/login', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        credentials: 'same-origin',
        body: JSON.stringify({
          username: userInput.value.trim(),
          password: passInput.value
        })
      });
      const text = await res.text();
      let data = null;
      try { data = text ? JSON.parse(text) : null; } catch (_) {}
      if (!res.ok) {
        showError((data && data.error) ? data.error : 'Usuário ou senha inválidos');
        passInput.select();
        return;
      }
      window.location.replace('/');
    } catch (_) {
      showError('Falha de comunicação com a central.');
    } finally {
      btn.disabled = false;
      btn.textContent = 'Entrar';
    }
  });
})();
</script>
</body>
</html>
)rawliteral";

}  // namespace WebAssets
