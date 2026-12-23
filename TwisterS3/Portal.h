#pragma once
const char portal[] PROGMEM=R"html(
<!doctype html>
<html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>Twister • Painel</title>
<style>
:root{color-scheme:dark;--bg:#0c1014;--box:#171d22;--line:#2d363f;--gray:#a7b2bd;--hi:#beff56;--ice:#6ee9e1}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:#f7f9fa;font:15px/1.45 system-ui,sans-serif}
main,header,nav{max-width:660px;margin:auto}header,nav,.row,.head{display:flex;align-items:center;justify-content:space-between;gap:10px}
header{padding:25px 18px 18px}header strong{font:900 italic 23px Arial;letter-spacing:-1px}strong i{color:var(--hi)}
small,.tag,big,output{font:600 12px ui-monospace,monospace;letter-spacing:.06em}small,.sub,p{color:var(--gray)}.tag{color:var(--hi);background:#202d1d;border-radius:20px;padding:7px 11px;letter-spacing:0}
nav{padding:8px 16px 12px;background:var(--bg);position:sticky;top:0;z-index:2;gap:4px}
nav button{flex:1;background:none;color:var(--gray);border:0;border-radius:12px;font-size:14px;padding:13px 4px}
nav .active{color:var(--bg);background:var(--hi)}main{padding:6px 16px 80px}
section{background:var(--box);padding:18px;margin:12px 0;border:1px solid #222c34;border-radius:18px}
h1{font-size:29px;letter-spacing:-1px;margin:10px 0 14px}h2{font-size:18px;letter-spacing:-.4px;margin:0}
p{margin:7px 0 15px;font-size:14px}button,input,select{color:inherit;background:#232c34;border:1px solid #36414a;border-radius:12px;padding:13px;font:600 15px system-ui;cursor:pointer;min-height:46px}
button:active{transform:scale(.97)}button:disabled{opacity:.45}input,select{width:100%;margin-top:6px;background:#101519;font-size:16px;font-weight:400}
input[type=checkbox]{width:19px;min-height:19px;margin:0 6px 0 0;vertical-align:middle;accent-color:var(--hi)}
label{display:block;color:#dce4eb;margin:15px 0;font-size:14px}
.primary{background:var(--hi);color:#142008;border-color:transparent;width:100%}.ghost{background:none;color:var(--gray);border:0;font-size:14px}
#ssidName{overflow-wrap:anywhere}#netText,output{color:var(--ice)}.fine{font-size:13px;color:var(--gray)}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px}.grid>*{min-width:0}
.metric{padding:14px;border-radius:13px;background:#0e1419}.metric b{display:block;font-size:27px;letter-spacing:-1px}.lit{color:var(--hi);box-shadow:inset 0 0 0 1px var(--hi)}
.axes{display:grid;grid-template-columns:repeat(3,1fr);gap:5px;margin-top:12px}
.axes div{padding:9px 4px;text-align:center;background:#101519;border-radius:10px;font:600 14px monospace}.axes small{display:block;margin-bottom:5px}
#level{width:130px;height:130px;border:1px solid #40505b;border-radius:50%;position:relative;margin:18px auto;background:radial-gradient(circle,transparent 34%,#38434c 35%,transparent 36%),linear-gradient(transparent 49%,#38434c 50%,transparent 51%),linear-gradient(90deg,transparent 49%,#38434c 50%,transparent 51%)}
#bubble{position:absolute;top:50%;left:50%;width:14px;height:14px;margin:-7px;border-radius:50%;background:var(--hi);box-shadow:0 0 15px #beff5688;transition:transform .25s}
.effect{display:flex;align-items:center;gap:14px;margin-top:10px;width:100%;text-align:left;padding:11px}.effect svg{width:82px;background:#0c1014;border-radius:9px}.effect span{flex:1}.effect small{display:block;margin-top:4px;font-weight:400}
.selected{border-color:var(--hi);color:var(--hi);background:#202b20}.quarters{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin-top:16px}.quarters button{padding:10px 4px}
.signal{padding:13px 0;border-top:1px solid var(--line)}.signal button{display:block;font-size:13px;padding:6px 10px;min-height:38px}.signal small{display:block;margin:5px 0}.signal output{text-align:right;line-height:1.6}
#keys{position:fixed;bottom:0;left:0;right:0;max-width:660px;margin:auto;display:flex;gap:6px;padding:9px 10px calc(9px + env(safe-area-inset-bottom));background:var(--bg);z-index:2}
#keys span{flex:1;border-radius:9px;padding:6px 0;background:#1a232c;text-align:center;color:var(--key);font:700 13px system-ui}
#keys span.on{color:#0c1014;background:var(--key)}
#keys small{display:block;color:inherit;font:600 11px system-ui}
#toast{position:fixed;bottom:82px;left:50%;transform:translateX(-50%);padding:12px 18px;border-radius:14px;background:#e4f1fc;color:#10161b;width:max-content;max-width:90%;box-shadow:0 6px 24px #0009;z-index:3}
[hidden]{display:none!important}progress{width:100%;accent-color:var(--hi)}footer{text-align:center;color:#80909b;font-size:12px;padding:14px 0}
</style></head>
<body><header><strong><i>///</i> TWISTER</strong><span class="tag" id="badge">Iniciando</span></header>
<nav><button>Painel</button><button>Tela</button><button>16 vias</button><button class="active">Wi-Fi</button></nav>
<aside id="keys" aria-label="Botões físicos do painel"><span id="key2" style="--key:#ff6262">B3<small></small></span><span id="key1" style="--key:#52ec98">B2<small></small></span><span id="key0" style="--key:#ff83bc">B1<small></small></span></aside>
<main>
<article hidden><h1>Instrumentos</h1>
<section><div class="head"><h2>Setas</h2><small>PC817 · EVENTOS</small></div><p>Contagem desde a partida do ESP.</p>
<div class="grid"><div class="metric" id="lt"><small>← ESQUERDA</small><b>—</b></div><div class="metric" id="rt"><small>DIREITA →</small><b>—</b></div></div></section>
<section><div class="head"><h2>Movimento</h2><output id="imu">—</output></div><div id="level"><span id="bubble"></span></div>
<small>ACELERAÇÃO · g</small><div class="axes" id="acc"></div><br><small>GIRO · °/s</small><div class="axes" id="gyro"></div>
<p>Deixe o GY-521 plano e imóvel por cerca de 2 segundos. Para alinhar o texto, use Tela → Orientação → Corrigir o topo da tela.</p>
<div class="row"><b id="calText"></b><button id="cal" onclick="send('cal')">Calibrar</button></div><progress hidden id="bar" max="200"></progress></section>
<button class="primary" onclick="tab(2)">Ver as 16 vias</button></article>
<article hidden><h1>Tela do painel</h1>
<section><div class="head"><h2>Animações</h2><output id="fps">Meta de 60 fps</output></div><p>Escolha um efeito e pressione o rosa no início. Verde avança, vermelho volta e rosa sai. Para avançar, segure por 0,8 s o vermelho no Líquido ou o verde no mapa automático.</p>
<p class="fine" id="nowPlaying" hidden></p>
<div id="drive" hidden><p>A seta azul acompanha a inclinação. A seta amarela indica a saída escolhida para a próxima esquina. B2 acelera e B3 freia até engatar a ré. Em ré, B2 freia e volta a avançar. Rosa retoma a demonstração. Outro toque volta ao início. Segure rosa por 2 s para alternar 2D e 2,5D.</p><p>🔴 Mercado · 🟢 Posto · ⚪ Casa · 🔵 Hospital</p><button id="pilot" onclick="send('pilot',data.pilot?0:1)">Demonstração</button></div>
<div id="styles"></div></section>
<section><div class="head"><h2>Orientação</h2><output id="angle">—</output></div>
<p>Gire a base e mantenha a posição por meio segundo. Escolha um ângulo para travar a imagem.</p>
<button id="autoRot" style="width:100%" onclick="send('rot',4)">Automática</button>
<div class="quarters" id="rot"></div>
<p class="fine" id="rotInfo"></p>
<details><summary>Corrigir o topo da tela</summary>
<p>Com a base em pé, escolha um ângulo fixo que deixe o texto legível. Aguarde meio segundo e salve esta posição como topo.</p>
<button id="align" disabled onclick="send('align')">Salvar topo e ativar automática</button></details></section>
<section><h2>Atalhos</h2><p>No início, verde abre a calibração e vermelho confirma a medição. Rosa volta ao início e abre as animações. Em Líquido, toque no verde para adicionar água ou segure por 2 s para reiniciar. Toque no vermelho para voltar ou segure por 0,8 s para avançar.</p>
<p>Em Líquido, a tela fica fixa. Incline ou gire a base para espalhar as gotas. O contador mede os quadros enviados ao LCD a cada segundo.</p></section></article>
<article hidden><h1>Mapa das 16 vias</h1>
<section><h2>Leitura em bancada</h2><p>As etiquetas seguem o desenho V12. Funções e polaridades da moto ainda precisam de confirmação. Nunca ligue o chicote direto ao ESP.</p>
<div id="channels"></div></section>
<section><h2>Conversão de pulsos</h2><p>Preencha só depois de medir. Sem fatores, as entradas habilitadas mostram pulsos e Hz.</p>
<label>REV · pulsos por volta do motor<input type="number" id="ppr" min="0" step="any" inputmode="decimal"></label>
<label>SPD · pulsos por volta da roda<input type="number" id="pprw" min="0" step="any" inputmode="decimal"></label>
<label>Circunferência da roda em metros<input type="number" id="circ" min="0" step="any" inputmode="decimal"></label>
<output id="converted">—</output></section>
<button class="primary" id="download">Exportar leitura JSON</button></article>
<article><h1>Conexão</h1>
<section id="phones" hidden>
<div class="head"><h2>Celulares</h2><output id="role"></output></div>
<p id="usage"></p>
<div id="guest" hidden>
<p>Visitantes podem acompanhar as leituras. Para administrar, abra este endereço no navegador normal do celular. No início do painel, segure o vermelho por 0,8 s e toque no verde.</p>
<form id="enroll"><label>Código da tela<input id="pin" inputmode="numeric" pattern="[0-9]{6}" maxlength="6" required autocomplete="off" placeholder="6 dígitos"></label>
<details><summary>Perdi o acesso de administrador</summary><p>Na tela do QR aberta pelo vermelho, segure o verde por 5 s até aparecer TROCAR ADMINS. Use o novo código e marque abaixo para substituir todos os administradores por este aparelho.</p>
<label><input type="checkbox" id="replace">Remover os administradores anteriores</label></details>
<button class="primary">Cadastrar este celular</button></form></div>
<div id="manage" hidden>
<form id="limits"><div class="grid"><label>Conexões simultâneas<select id="limit"></select></label><label>Administradores<select id="slots"></select></label></div>
<button class="primary">Salvar limites</button></form>
<p class="fine">Para incluir outro administrador, reserve uma vaga e use o código da tela no outro celular. Mudar o limite de conexões pode interromper o Wi-Fi por alguns segundos.</p>
<div id="admins"></div></div></section>
<section><div class="head"><h2 id="ssidName">Twister S3</h2><small>2,4 GHz</small></div><p id="netText">Consultando o painel…</p>
<div class="row"><button onclick="tab(0)">Ver painel →</button><button class="ghost" id="forget">Esquecer rede</button></div></section>
<section id="setup" hidden><div class="head"><h2>Configurar Wi-Fi</h2><button id="scan">Buscar redes</button></div>
<form id="join"><label id="list">Redes disponíveis<select id="networks"><option value="">Toque em Buscar redes</option></select></label>
<label><input type="checkbox" id="hidden">Rede oculta ou inserir nome</label>
<label id="manual" hidden>Nome da rede (SSID)<input id="ssid" maxlength="32" autocomplete="off" autocapitalize="none" spellcheck="false"></label>
<label>Senha<input id="pass" type="password" autocomplete="new-password" maxlength="63" placeholder="Deixe vazio se a rede for aberta"></label>
<label><input type="checkbox" id="show">Mostrar senha</label><button class="primary" id="connect">Conectar à rede</button></form>
<p class="fine">O celular pode indicar “sem internet”. Permaneça na rede do ESP. Se a conexão cair ao trocar de canal, leia o QR novamente.</p></section>
<section id="lan" hidden>Para alterar a rede, conecte o celular ao Wi-Fi do ESP usando o QR inicial.</section>
</article>
<footer id="foot">TWISTER S3 · V26 · BANCADA</footer></main><div id="toast" hidden role="status"></div>
<script>
const $=id=>document.getElementById(id);
const key=location.hash.slice(1);
const direct=location.hostname==='192.168.4.1';
const tabs=[...document.querySelectorAll('nav button')];
let phone='',limitsShown='',listShown='';
if(direct){
 try{
  phone=localStorage.getItem('twister24')||'';
  if(!/^[a-f0-9]{32}$/.test(phone)){
   phone=Array.from(crypto.getRandomValues(new Uint8Array(16)),x=>x.toString(16).padStart(2,'0')).join('');
   localStorage.setItem('twister24',phone)
  }
 }catch{phone=''}
}
for(let i=1;i<=4;i++)$('limit').add(new Option(i,i));
function roles(n){
 $('slots').replaceChildren();
 for(let i=1;i<=+$('limit').value;i++)$('slots').add(new Option(i,i));
 $('slots').value=Math.min(n,+$('limit').value)
}
$('limit').onchange=()=>roles(+$('slots').value);
$('limits').onsubmit=async e=>{
 e.preventDefault();await send('limits',$('limit').value,{slots:$('slots').value})
};
$('enroll').onsubmit=async e=>{
 e.preventDefault();
 if(!phone){toast('Abra no navegador com armazenamento local ativo');return}
 const replace=+$('replace').checked;
 if(replace&&!confirm('Substituir todos os administradores por este aparelho?'))return;
 if(await send('pair',$('pin').value,{replace}))$('enroll').reset()
};
function showPhones(d){
 $('phones').hidden=!direct;
 $('role').textContent=d.admin?'Administrador':'Visitante';
 $('usage').textContent=d.clients+' de '+d.limit+' conectados · '+d.registered+' de '+d.slots+' administradores';
 $('guest').hidden=d.admin;$('manage').hidden=!d.admin;
 $('setup').hidden=$('forget').hidden=!d.admin;
 if(!d.admin){
  $('admins').replaceChildren();listShown=limitsShown='';waiting=false;return
 }
 const limits=d.limit+'/'+d.slots;
 if(limitsShown!==limits){
  limitsShown=limits;$('limit').value=d.limit;roles(d.slots)
 }
 const list=d.self+d.admins.join();
 if(list===listShown)return;
 listShown=list;$('admins').replaceChildren();
 for(const id of d.admins){
  const row=document.createElement('div');row.className='row signal';
  row.textContent=(id===d.self?'Este celular':'Admin')+' · '+id.slice(-6);
  if(id!==d.self){
   const b=document.createElement('button');b.textContent='Remover';
   b.onclick=()=>{if(confirm('Retirar o acesso de administrador deste aparelho?'))send('revoke',id)};
   row.append(b)
  }
  $('admins').append(row)
 }
}
let data,timeout,waiting=false,first=true;
function tab(n){
 tabs.forEach((b,i)=>{b.classList.toggle('active',i===n);document.querySelectorAll('article')[i].hidden=i!==n});
 window.scrollTo(0,0)
}
tabs.forEach((b,i)=>b.onclick=()=>tab(i));
function toast(msg){
 $('toast').textContent=msg;$('toast').hidden=false;clearTimeout(timeout);
 timeout=setTimeout(()=>$('toast').hidden=true,3200)
}
async function api(path,args){
 const options={headers:{'X-Twister':key||'ap'},cache:'no-store'};
 if(phone)options.headers['X-Phone']=phone;
 if(args){options.method='POST';options.body=new URLSearchParams(args)}
 const r=await fetch('/api/'+path,options);
 if(!r.ok)throw Error(await r.text());
 return args?r.text():r.json()
}
async function send(a,v=0,extra={}){
 try{toast(await api('set',{a,v,...extra}));return true}
 catch(e){toast(e.message);return false}
}
const art=[
 '<path d="M10 45 A32 32 0 0 1 74 45" stroke-dasharray="3 3" stroke-width="7"/><path d="M42 45L62 22" stroke="#ff885a" stroke-width="4"/>',
 '<circle cx="42" cy="29" r="20"/><circle cx="42" cy="29" r="13" stroke="#63aacd"/><circle cx="42" cy="29" r="5" fill="currentColor"/><circle cx="62" cy="29" r="3" fill="#fff"/>',
 '<circle cx="42" cy="23" r="13" stroke="none" fill="#ff885a"/><path d="M10 36H74M10 42H74M10 50H74M42 36L20 54M42 36L64 54"/>',
 '<circle cx="42" cy="29" r="22" stroke="#63aacd"/><path d="M20 30 Q30 36 42 29 T64 28 A22 22 0 0 1 20 30" fill="#087dca" stroke="#6ee9e1"/><circle cx="47" cy="38" r="3" stroke="white"/><circle cx="35" cy="42" r="1" stroke="white"/>',
 '<path d="M16 29L29 7H55L68 29L55 51H29ZM27 26L37 15L52 18L57 32L47 43L32 40Z"/><circle cx="42" cy="29" r="5" stroke="#63aacd"/>',
 '<circle cx="42" cy="29" r="22" stroke="#63aacd"/><circle cx="42" cy="29" r="12" stroke="#63aacd"/><path d="M42 29V7Q55 7 61 18Z" fill="#377953"/><circle cx="31" cy="38" r="2" stroke="#ff885a"/>',
 '<rect x="13" y="4" width="58" height="50" rx="11" fill="#63aacd" fill-opacity=".14" stroke="none"/><path d="M23 21H61M32 8V47M54 10V48M20 37H62" stroke="#457281"/><path d="M29 47V36H42V26H55V10"/><path d="M42 20L34 38L42 34L50 38Z" fill="#2698ff" stroke="white"/><circle cx="55" cy="10" r="4" fill="#ffbc29"/>'
];
const effects=['Redline','Órbita','Horizonte','Líquido','Túnel','Radar','Minimapa'];
const descriptions=['Ponteiro esportivo','Anéis de luz','Estrada ao pôr do sol','144 a 432 gotas · tela fixa','Passagem por anéis de luz','Varredura com ecos','Dirija pelas ruas · A ↔ B'];
effects.forEach((s,i)=>{
 let b=document.createElement('button');b.className='effect';
 b.innerHTML='<svg viewBox="0 0 84 58" fill="none" stroke="#beff56" stroke-width="2">'+art[i]+'</svg><span>'+s+'<small>'+descriptions[i]+'</small></span>▶';
 b.onclick=()=>send('style',i);$('styles').append(b)
});
for(let i=0;i<4;i++){
 const b=document.createElement('button');b.textContent=i*90+'°';b.onclick=()=>send('rot',i);$('rot').append(b)
}
const names=['IGN','LT','SIDE','BK','FUEL','N?','GND A','Temp','REV','BAT+','SPD','GND B','SPD+','RT','GND C','LP'];
const types=['Digital','Seta esquerda','Digital','Indefinido','ADC1','Digital','Retorno','ADC2','Pulsos','ADC2','Pulsos','Retorno','Alimentação?','Seta direita','Retorno','Indefinido'];
names.forEach((n,i)=>{
 const el=document.createElement('div');el.className='row signal';
 el.innerHTML='<div><b>T'+String(i+1).padStart(2,'0')+' · '+n+'</b><small></small></div><div><output></output><button hidden></button></div>';
 el.querySelector('button').onclick=async()=>{
  const on=!data.channels[i].on;
  if(on&&!confirm('Ativar '+n+' até reiniciar? Confirme que a interface foi validada e entrega um sinal protegido compatível com 3,3 V. Nunca conecte a moto diretamente.'))return;
  await send('input',i,{verified:1,on:+on})
 };
 $('channels').append(el)
});
function showChannels(d){
 d.channels.forEach((c,i)=>{
  const el=$('channels').children[i],b=el.querySelector('button');
  el.querySelector('small').textContent=types[i]+(c.pin>=0?' · IO'+c.pin:'');
  b.hidden=c.pin<0||i===1||i===13;b.textContent=c.on?'Desativar':'Ativar';
  let msg=c.pin<0?'Sem GPIO':'';
  if(c.on){
   if('hz' in c)msg=c.hz.toFixed(1)+' Hz · '+c.count;
   else if('count' in c)msg=(c.v?'Ativa':'Inativa')+' · '+c.count;
   else if(types[i].startsWith('ADC'))msg=c.v<0?'ADC indisponível':c.v+' / 4095';
   else msg=c.v?'Alto':'Baixo'
  }
  el.querySelector('output').textContent=msg
 });
 const r=d.channels[8],s=d.channels[10],a=+$('ppr').value,b=+$('pprw').value,c=+$('circ').value;
 $('converted').textContent=(r.on&&a>0?(60*r.hz/a).toFixed(0):'—')+' rpm   ·   '+(s.on&&b>0&&c>0?(3.6*s.hz*c/b).toFixed(1):'—')+' km/h'
}
function render(d){
 data=d;
 for(let i=0;i<3;i++){
  const key=$('key'+i);
  key.querySelector('small').textContent=d.actions?.[i]||'—';
  key.classList.toggle('on',!!d.buttons?.[i]||d.recent?.[i]===true);
 }
 if(first){tab(direct?3:0);first=false}
 $('badge').textContent=direct?(d.admin?'● Admin':'● Visitante'):'● Leitura';
 $('foot').textContent=d.ap+' · V26 · '+d.uptime+' s';
 $('netText').textContent=d.net+(d.ip?' · '+d.ip:'');
 $('ssidName').textContent=d.ssid||d.ap;
 showPhones(d);
 $('connect').disabled=$('scan').disabled=d.joining||d.scan;
 $('scan').textContent=d.scan?'Buscando…':'Buscar redes';
 ['lt','rt'].forEach((id,i)=>{
  const c=d.channels[i?13:1];$(id).classList.toggle('lit',!!c.v);$(id).querySelector('b').textContent=c.count
 });
 $('imu').textContent=d.imu?'MPU · 0x'+d.imu.toString(16):'Sem sensor';
 $('bubble').hidden=!d.imu;
 if(d.imu)$('bubble').style.transform='translate('+d.motion[0]*52+'px,'+(-d.motion[1]*52)+'px)';
 ['acc','gyro'].forEach((id,k)=>{
  $(id).innerHTML=[0,1,2].map(i=>'<div><small>'+'XYZ'[i]+'</small>'+(d.imu?d.motion[3*k+i].toFixed(k?1:3):'—')+'</div>').join('')
 });
 $('cal').disabled=!d.imu||d.samples>=0;$('bar').hidden=d.samples<0;$('bar').value=d.samples;
 $('calText').textContent=d.imu?d.cal:'Verifique o GY-521';
 $('fps').textContent=!d.playing?'Meta de 60 fps':d.fps?d.fps.toFixed(1).replace('.',',')+' fps':'Medindo…';
 $('nowPlaying').hidden=!d.playing;
 $('nowPlaying').textContent='Em loop · '+effects[d.activeStyle]+(d.activeStyle===3&&!d.imu?' · Sem sensor':'');
 $('drive').hidden=!(d.playing&&d.activeStyle===6);
 if(!$('drive').hidden){
   $('pilot').textContent=d.pilot?'Assumir direção':'Demonstração A ↔ B';
   $('nowPlaying').textContent='Minimapa · '+(d.angled?'2,5D':'2D')+' · '+(d.pilot?'Auto':d.reverse?'Ré':'Manual')+' · '+d.simKph+' km/h · '+d.simMeters+' m até '+d.destination;
 }
 $('angle').textContent=d.rot*90+'° · '+(d.rotationLocked?effects[d.activeStyle]:d.autoRot?'Auto':'Fixa');
 $('autoRot').classList.toggle('selected',!!d.autoRot && !d.rotationLocked);
 for(const button of [$('autoRot'),...$('rot').children])button.disabled=!!d.rotationLocked;
 $('align').disabled=!!d.rotationLocked || !d.canAlign;
 $('rotInfo').textContent=d.rotationLocked?'Tela fixa durante este efeito. Ao sair, a orientação volta ao modo escolhido.':!d.imu?'Sensor ausente. A tela mantém o ângulo atual.':d.autoRot?'Na mesa, faça um giro de 90° e pare. Em pé, a tela segue a inclinação.':'Rotação bloqueada no ângulo escolhido.';
 ['rot','styles'].forEach((k,j)=>[...$(k).children].forEach((b,i)=>b.classList.toggle('selected',i===(j?d.style:d.autoRot?-1:d.rot))));
 showChannels(d);
 for(const b of document.querySelectorAll('#styles button,#channels button,#pilot')){
  b.disabled=!d.admin
 }
 if(!d.admin)for(const b of document.querySelectorAll('#cal,#rot button,#autoRot,#align'))b.disabled=true;
}
async function poll(){
 try{
  const d=await api('status');render(d);
  if(waiting&&!d.scan){
   const nets=await api('networks');waiting=false;
   $('networks').options.length=0;$('networks').add(new Option(nets.length?'Escolha a rede':'Nenhuma rede encontrada',''));
   nets.forEach(n=>$('networks').add(new Option(n.name+' · '+n.rssi+' dBm'+(n.open?' · aberta':''),n.name)))
  }
 }catch(e){document.querySelectorAll('#keys span').forEach(k=>k.classList.remove('on'));$('badge').textContent='Sem conexão';$('netText').textContent=e.message}
 setTimeout(poll,650)
}
$('lan').hidden=direct;
$('scan').onclick=async()=>{if(await send('scan')){waiting=true;$('hidden').checked=false;$('hidden').onchange()}};
$('hidden').onchange=()=>{$('manual').hidden=!$('hidden').checked;$('list').hidden=$('hidden').checked};
$('show').onchange=()=>$('pass').type=$('show').checked?'text':'password';
$('join').onsubmit=async e=>{
 e.preventDefault();const name=$($('hidden').checked?'ssid':'networks').value;
 if(!name){toast('Escolha ou informe uma rede');return}
 if(await send('join',name,{pass:$('pass').value}))$('pass').value=''
};
$('forget').onclick=()=>{if(confirm('Remover o Wi-Fi salvo na placa?'))send('forget')};
$('download').onclick=()=>{
 if(!data)return;
 const a=document.createElement('a');
 a.href=URL.createObjectURL(new Blob([JSON.stringify({...data,names,types},null,2)],{type:'application/json'}));
 a.download='twister-'+data.uptime+'.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),5000)
};
poll();
</script></body></html>
)html";
