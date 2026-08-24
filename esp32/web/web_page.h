// web_page.h —— 网页前端（HTML+CSS+JS），以 C++ 原始字符串方式内嵌进固件
// 修改网页只需改这里，无需改动 wifi.ino 的其余逻辑
#ifndef WEB_PAGE_H
#define WEB_PAGE_H

const char WEB_PAGE[] = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>桌面宠物控制</title>
</head><body style="font-family:sans-serif;text-align:center">
<h2>🐶 桌面宠物控制</h2>
<div style="display:grid;grid-template-columns:1fr 1fr;gap:8px;max-width:340px;margin:0 auto">
<button onclick="cmd('relax')">放松趴下</button>
<button onclick="cmd('squat')">蹲下</button>
<button onclick="cmd('stand')">直立</button>
<button onclick="cmd('lie')">趴下</button>
<button onclick="cmd('walk')">前进</button>
<button onclick="cmd('back')">后退</button>
<button onclick="cmd('left')">左转</button>
<button onclick="cmd('right')">右转</button>
<button onclick="cmd('waggle')">摇摆</button>
<button onclick="cmd('tail')">摇尾巴</button>
<button onclick="cmd('jump_f')">向前跳</button>
<button onclick="cmd('jump_b')">向后跳</button>
<button onclick="cmd('greet')">打招呼</button>
<button onclick="cmd('stretch')">伸懒腰</button>
<button onclick="cmd('leg_stretch')">拉伸腿</button>
<button onclick="cmd('speed_up')">移动加速</button>
<button onclick="cmd('light_on')">开灯</button>
<button onclick="cmd('light_off')">关灯</button>
<button onclick="cmd('breath_on')">呼吸灯开</button>
<button onclick="cmd('breath_off')">呼吸灯关</button>
<button onclick="cmd('battery')">显示电量</button>
</div>
<hr>
<h3>🤖 AI 文本控制（DeepSeek）</h3>
<p style="color:#888">例如：向前走两步，然后摇尾巴；跳一下</p>
<textarea id="q" rows="2" cols="24" placeholder="输入自然语言指令"></textarea><br>
<button onclick="sendAsk()">发送</button>
<p>AI 执行结果：<b id="ai">-</b></p>
<script>
function cmd(n){ fetch('/cmd?name='+n).then(r=>r.text()).then(t=>console.log(t)); }
function sendAsk(){
  const t = document.getElementById('q').value;
  if(!t) return;
  document.getElementById('ai').innerText = '⏳ 正在执行…';
  fetch('/ask?q='+encodeURIComponent(t))
    .then(r=>r.text())
    .then(x=>{ document.getElementById('ai').innerText = x; })
    .catch(()=>{ document.getElementById('ai').innerText = '❌ 请求失败'; });
}
</script>
</body></html>
)rawliteral";

#endif // WEB_PAGE_H
