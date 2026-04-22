# LLM 기반 CLI TRPG 프로젝트 계획서

## 1. 프로젝트 개요

CLI 환경에서 동작하는 LLM 기반 텍스트 TRPG. 정적으로 스크립팅된 스토리만 출력하는 기존 텍스트 RPG와 달리, LLM이 이벤트와 서사를 동적으로 생성하여 매 플레이마다 다른 경험을 제공하는 것을 목표로 한다.

**핵심 차별점**
- 스토리/서사뿐 아니라 **이벤트 자체**를 AI가 생성
- 주사위 Roll 값이 AI 프롬프트에 입력되어, 값에 기반한 이벤트가 생성됨
- 이벤트 생성 시 **아이템도 함께 생성** — 이벤트 컨텍스트와 일관된 아이템을 LLM이 설계
- **Knowledge Graph**로 이벤트·아이템·엔티티 간 관계를 저장, LLM 프롬프트에 컨텍스트로 주입하여 세계관 일관성 유지
- 기존 텍스트 RPG의 "컨텐츠 부족" 문제를 AI의 무한 생성력으로 극복

---

## 2. 팀 구성 / 역할 분담

| 파트 | 담당 | 비고 |
|------|------|------|
| AI (LLM 통합, 프롬프트 엔지니어링, 이벤트 생성 파이프라인) | 차서훈 | 전담 |
| 텍스트 RPG 본체 (게임 루프, 전투, UI, 데이터) | 나머지 3인 | 필요 시 차서훈 지원 |

---

## 3. 세계관 및 게임 설정

가장 기본적이고 구현 비용이 낮은 설정으로 시작:

- **장르**: 중세 + 마법 + 판타지
- **진행 구조**: 목표 설정 → 성장 → 보스 처치
- **엔딩 조건 (v1)**: 이벤트와 전투를 일정 횟수 반복 후 보스전 클리어

향후 확장 여지는 남겨두되, 데모 단계에서는 가장 **쉬운** 세팅으로 고정.

---

## 4. 게임 루프 (Basic Logic)

```
  ┌─────────────┐
  │  게임 시작   │
  └──────┬──────┘
         │
         ▼
  ┌──────────────────┐      ┌──────────────┐
  │  이벤트 생성 단계  │ <─── │  d20 Roll    │
  │   (AI 생성)       │      │  → AI 입력   │
  └──────┬───────────┘      └──────────────┘
         │
         ▼
   [전투 이벤트?]
    ├─ Yes ─► 전투 단계 (JRPG 턴제)
    └─ No  ─► 비전투 이벤트 처리 (서사, 선택지, 아이템 획득)
         │
         ▼
   [체크포인트 이벤트 도달?]
    └─ Yes ─► 다음 Act으로 진행
         │
         ▼
   [체크포인트 4회 완료?]
    └─ Yes ─► 보스전
         │
         ▼
  ┌─────────────┐
  │    엔딩     │
  └─────────────┘
```

- **이벤트 단계**: d20 Roll 값을 AI에 입력 → AI가 값과 KG 컨텍스트에 맞는 이벤트 생성
- **이벤트 분기**: 생성된 이벤트는 **전투 이벤트**와 **비전투 이벤트**로 나뉨
  - 전투 이벤트: JRPG 스타일 턴제 전투로 전환
  - 비전투 이벤트: 서사, NPC 조우, 함정, 휴식, 발견 등 텍스트 기반 처리
- **체크포인트 이벤트**: 스토리 진행을 고정하는 핵심 이벤트. **총 4개** 고정 배치
- **종료 조건 (v1)**: 체크포인트 4회 통과 → 보스전 → 엔딩
- **이벤트 반복 횟수**: 체크포인트 간 2~3회 이벤트 → 보스전까지 총 약 10~14회 반복

---

## 5. 이벤트 시스템

### 5.1 기본 원칙
- **d20** Roll 값을 AI 프롬프트에 주입 → AI가 값에 맞는 이벤트 생성
- 주사위는 **이벤트를 정할 때만** 사용 (전투 내부 판정에는 개입하지 않음)
- 생성된 이벤트는 **전투 이벤트** 또는 **비전투 이벤트**로 분류됨
  - 전투 이벤트: 몬스터 조우, 적대적 NPC 등 → 전투 단계로 전환
  - 비전투 이벤트: 발견, NPC 대화, 함정, 휴식, 보물 등 → 텍스트 기반 처리

### 5.2 체크포인트 이벤트 (AI 생성, 타이밍만 고정)
AI가 게임 진행에 핵심적인 이벤트를 놓치거나 페이싱이 무너질 위험이 존재한다. 다만 체크포인트의 **내용까지 하드코딩할 필요는 없다** — 지나간 스토리는 다음 루프에서 중요도가 떨어지므로, 체크포인트도 AI가 그 시점에 즉석 생성한다.

**체크포인트 정책**
- **타이밍은 4개 고정**: **3번째, 6번째, 9번째, 12번째 이벤트** (각 Act당 일반 이벤트 2회 + 체크포인트 1회 = 3회)
- **내용은 AI 생성** — 해당 타이밍에 도달하면 프롬프트에 `is_checkpoint: true` 플래그를 주입하여 "이번은 스토리의 큰 전환점 이벤트다"라는 지시를 추가
- 체크포인트 4회 통과 후 (12번째 이벤트 이후) → 보스전 트리거
- **총 이벤트 수: 12회 + 보스전**

**이벤트 풀 구분은 불필요**
이전 버전에서 언급한 "체크포인트 풀 vs AI 생성 풀" 구분은 폐기한다. 모든 이벤트는 동일한 생성 파이프라인을 타고, 체크포인트 타이밍에서만 프롬프트 지시가 달라질 뿐이다.

### 5.3 이벤트 + 아이템 생성 플로우

```
d20 Roll
     │
     ▼
KG 쿼리 ─────────────────────────────────────────┐
(현재 위치, 보유 아이템, 경험한 이벤트, 인접 몬스터)  │
     │                                           │
     ▼                                           │
LLM 프롬프트 (Roll 값 + KG 컨텍스트 주입) ◄────────┘
     │
     ▼
구조화된 JSON 출력
  {
    "event": {
      "title", "description",
      "category": "combat" | "non_combat",
      "subtype": "monster" | "discovery" | "npc" | "trap" | "rest" | ...
    },
    "items": [ { "name", "type", "effect", "rarity" }, ... ]   // 1~2개
  }
     │
     ├──► category == combat  → 전투 단계로 전환
     ├──► category == non_combat → 텍스트/선택지 처리
     ├──► 아이템 → 인벤토리에 추가
     └──► KG 업데이트 (새 노드 / 엣지 추가)
```

LLM 출력은 항상 JSON 구조체로 강제 (자유 텍스트 금지) → 파싱 실패 시 **재시도 로직**으로 처리. fallback 이벤트 풀은 운용하지 않는다 (Gemma 4의 instruction following을 신뢰, 재시도로 해결 가능하다고 판단).

### 5.4 아이템 생성 원칙

아이템은 이벤트와 **같은 LLM 호출**에서 생성된다. 별도 호출로 분리하지 않음 (latency + 일관성 문제).

**개수 제한: 이벤트당 1~2개** (0개 허용하지 않음. 최소 1개 보장)

**아이템 스펙**

| 필드 | 설명 |
|------|------|
| `name` | 아이템 이름 |
| `type` | `weapon` / `armor` / `consumable` / `key` |
| `effect` | 효과 설명 (수치 포함) |
| `rarity` | `common` / `uncommon` / `rare` |
| `source_event` | 생성된 이벤트 ID (KG 엣지용) |

**컨텍스트 일관성 예시**
- 화염 던전 이벤트 → 불꽃 속성 무기, 내열 갑옷
- 고대 유적 이벤트 → 마법 두루마리, 고대 열쇠 (key 타입)
- KG에 이미 "화염 저항 갑옷"이 존재하면 → 중복 생성 억제

---

## 6. Knowledge Graph

### 6.1 개요

플레이 중 등장하는 **지속적 스토리 요소**(아이템, 몬스터, 장소, 효과)와 그 관계를 **방향 그래프**로 관리한다. LLM은 생성 전 KG를 쿼리해 컨텍스트를 받고, 생성 후 결과를 KG에 기록한다.

**저장 원칙: 스토리 요소만 영속, 이벤트는 휘발**
- 이벤트 자체는 KG에 저장하지 않는다
- 이유: 지나간 이벤트는 다음 루프의 생성에 직접 영향을 주지 않으며, 저장하면 그래프만 비대해진다
- 대신 이벤트가 "남긴 것"(획득 아이템, 조우한 몬스터, 발견한 장소 등)만 KG에 기록
- 몬스터는 처치 후에도 "이 지역에 이 종류의 적이 존재했다"는 정보로 유지 가능 (필요 시)

```
      ┌──────────┐   drops    ┌──────────┐   has_effect  ┌──────────┐
      │ Monster  │ ─────────► │   Item   │ ─────────────► │  Effect  │
      └─────┬────┘            └─────┬────┘                └──────────┘
            │                       │ counters
            │ found_in              ▼
            ▼                  ┌──────────┐
      ┌──────────┐             │ Monster  │
      │ Location │ ◄───────────┴──────────┘
      └──────────┘   found_in
            ▲
            │ visited
      ┌─────┴────┐   has      ┌──────────┐
      │  Player  │ ──────────► │   Item   │
      └──────────┘             └──────────┘
```

### 6.2 노드 타입

| 노드 | 주요 속성 |
|------|-----------|
| `Item` | id, name, type, effect, rarity |
| `Monster` | id, name, hp, skill_ids, status (alive/defeated) |
| `Player` | id, hp, level, inventory |
| `Location` | id, name, biome |
| `Effect` | id, stat, delta |

> **Event 노드는 운용하지 않는다.** 이벤트는 처리 직후 소멸하며, 그 결과(생성된 아이템·조우한 몬스터·방문한 장소)만 위 노드로 남는다.

### 6.3 엣지 타입

| 엣지 | 방향 | 의미 |
|------|------|------|
| `drops` | Monster → Item | 몬스터가 드롭하는 아이템 |
| `has_effect` | Item → Effect | 아이템 효과 |
| `counters` | Item → Monster | 이 몬스터에 유리한 아이템 |
| `has` | Player → Item | 인벤토리 보유 |
| `found_in` | Item/Monster → Location | 해당 장소에서 등장/획득됨 |
| `visited` | Player → Location | 방문한 장소 기록 |

`source_event`와 같이 이벤트를 참조하던 엣지는 모두 제거한다. 아이템의 기원 맥락이 필요하면 `found_in`으로 대체한다.

### 6.4 KG의 두 가지 역할

**Read (프롬프트 컨텍스트 주입)**
이벤트 생성 전, 현재 플레이어 위치 노드를 시작점으로 BFS 탐색하여 관련 스토리 요소를 추출 → LLM 프롬프트에 삽입. 이를 통해 LLM이 "이미 이 아이템은 가지고 있다" / "이 지역에 이 몬스터가 존재한다" 등을 인지할 수 있음.

**컨텍스트 주입 원칙: 토큰 비용 중점**
- BFS depth는 **1-hop을 기본**으로 하고, 필요한 경우에만 2-hop까지 확장
- 전체 인벤토리 덤프 금지. 최근 획득 아이템 N개, 인접 노드만 요약 주입
- 노드 속성도 풀 덤프 금지. 요약 문자열(`"{name}({type}, {rarity})"` 형태)로 압축
- 중복 정보는 KG 레벨에서 제거 후 프롬프트 구성
- **프롬프트 입력 토큰 예산: 약 2,000 토큰 상한** (전체 4K context budget 내에서, KG 부분은 ~1,000 토큰 이내 권장)
- 초과 시 오래된/덜 관련된 노드부터 드롭

**Write (생성 결과 반영)**
LLM이 이벤트 + 아이템을 출력한 직후, **결과 요소만** KG에 노드/엣지로 기록한다:
- 생성된 아이템 → `Item` 노드, `Player -has-> Item` 엣지
- 조우한 몬스터 → `Monster` 노드, `found_in` 엣지, 처치 시 `status: defeated`
- 새 장소 → `Location` 노드, `Player -visited-> Location` 엣지

이벤트 자체는 기록하지 않는다.

### 6.5 구현 전략

- **v1 (DEMO)**: **networkx `DiGraph`** 기반 인메모리 그래프로 확정
  - 노드 속성은 dict로 유지 (`G.add_node(id, **attrs)`)
  - BFS 쿼리는 `nx.bfs_tree` 또는 `nx.single_source_shortest_path_length`로 depth 제한
- **v2**: `nx.node_link_data` → JSON 직렬화로 세이브/로드 연동
- **v3 (확장 필요 시)**: 경량 그래프 DB (ex. SQLite + adjacency list)로 이관

---

## 7. LLM 백엔드 설계

### 7.1 로컬 LLM 백엔드 선택

**초기 구현: Ollama + Gemma 4 26B**

현 단계는 학부 수준 프로젝트로, 빠른 셋업과 낮은 운영 비용이 우선이다. Ollama는 모델 다운로드·실행·API 서빙을 단일 CLI로 처리하고 REST API가 간단해 프로토타이핑에 적합하다.

선택 근거:
- 설치·실행이 CLI 1~2줄로 끝남 → 팀원 전원이 로컬에서 동일 환경 재현 가능
- OpenAI 호환 엔드포인트 지원 → 추후 외부 API 교체 시 코드 변경 최소화
- 모델 관리(다운로드·버전·삭제)를 Ollama가 담당, 개발 피로도 낮음

**초기 모델: `gemma4:26b`**
- Google Gemma 4 (2026-04 공개, Apache 2.0 라이선스)
- MoE 구조: 총 26B 파라미터, 추론 시 약 4B만 활성 → 26B급 품질을 유지하면서 추론 비용은 상대적으로 낮음
- 128K context window 지원 (실제 운용 예산은 별도 제한, 섹션 7.2 참고)
- GGUF 네이티브 지원 → 추후 llama.cpp 마이그레이션 시 모델 교체 불필요

```bash
ollama pull gemma4:26b
ollama run gemma4:26b
```

### 7.2 개발/실행 환경 기준 (Reference Machine)

기준 개발 머신은 다음 스펙으로 가정한다:
- GPU: **RTX 4070 Ti Super (VRAM 16GB)**
- RAM: **DDR5 64GB**

이 환경에서 `gemma4:26b` Q4 실행 시 VRAM이 상당히 빠듯하다 (모델 가중치 ~15GB + KV cache). 다음 전제를 둔다:
- **Quantization**: Q4_K_M 권장. 더 빠듯하면 Q3_K_M으로 다운
- **Context window 실운용값**: 이론상 128K지만 **실제 운용은 4,096 토큰으로 제한** → KV cache 부담 감소
- **MoE 특성 활용**: 활성 전문가만 VRAM에 유지, 비활성 전문가는 RAM 오프로드 (Ollama 자동 처리)
- **동시성**: 단일 요청 기준, 병렬 호출은 가정하지 않음

성능이 기대 이하면 고려할 순서:
1. Quantization 레벨 하향 (Q4 → Q3)
2. Context window 축소 (4K → 2K)
3. 모델 사이즈 다운그레이드 (`gemma4:e4b` 등)
4. llama.cpp로 마이그레이션 (섹션 7.6)

### 7.3 백엔드 추상화 원칙

애플리케이션 로직(이벤트 파이프라인, 전투, KG)은 LLM 백엔드가 무엇인지 알아선 안 된다. 호출 레이어를 인터페이스로 분리한다.

```python
# llm/interface.py
class LLMBackend(ABC):
    @abstractmethod
    def generate(self, prompt: str, **kwargs) -> str: ...

    @abstractmethod
    def chat(self, messages: list[dict], **kwargs) -> str: ...

# llm/ollama_backend.py
class OllamaBackend(LLMBackend):
    def generate(self, prompt, **kwargs):
        # POST /api/generate
        ...
    def chat(self, messages, **kwargs):
        # POST /api/chat
        ...

# llm/llamacpp_backend.py  ← 지금은 stub, 추후 구현
class LlamaCppBackend(LLMBackend): ...

# 게임 로직에서는 타입만 참조
class EventGenerator:
    def __init__(self, llm: LLMBackend): ...
```

**주의**: Ollama 전용 기능(`/api/pull`, `/api/show`, Modelfile 문법 등)은 초기화·설정 코드에서만 사용한다. 게임 로직 레이어에서 직접 호출하지 않는다.

### 7.4 Structured Output 설계 방침

이벤트·아이템 생성 결과는 **JSON Schema 기반**으로 설계한다. 백엔드가 바뀌어도 출력 형식이 유지되어야 하기 때문이다.

```json
{
  "$schema": "http://json-schema.org/draft-07/schema#",
  "type": "object",
  "required": ["event", "items"],
  "properties": {
    "event": {
      "type": "object",
      "required": ["title", "description", "category", "subtype"],
      "properties": {
        "title":       { "type": "string" },
        "description": { "type": "string" },
        "category":    { "enum": ["combat", "non_combat"] },
        "subtype":     { "enum": ["monster", "discovery", "npc", "trap", "rest", "treasure"] }
      }
    },
    "items": {
      "type": "array",
      "minItems": 1,
      "maxItems": 2,
      "items": {
        "required": ["name", "type", "effect", "rarity"],
        "properties": {
          "name":   { "type": "string" },
          "type":   { "enum": ["weapon", "armor", "consumable", "key"] },
          "effect": { "type": "string" },
          "rarity": { "enum": ["common", "uncommon", "rare"] }
        }
      }
    }
  }
}
```

- Ollama의 `format: "json"` 옵션은 편의상 활용하되, 스키마 검증은 **애플리케이션 레이어에서 별도 수행**한다
- 파싱 실패 시 재시도 로직 필수 (최대 N회). fallback 이벤트 풀은 운용하지 않음
- llama.cpp의 grammar-based sampling으로도 동일한 스키마를 적용할 수 있도록 스키마를 공용 파일(`schemas/event_item.json`)로 분리

### 7.5 설정 외부화

백엔드 타입, 엔드포인트, 모델명은 코드에 하드코딩하지 않는다.

```toml
# config.toml
[llm]
backend     = "ollama"                  # "ollama" | "llamacpp"
base_url    = "http://localhost:11434"
model       = "gemma4:26b"
temperature = 0.7
max_tokens  = 512
num_ctx     = 4096                      # 실운용 context window (섹션 7.2)
keep_alive  = -1                        # 세션 동안 모델 유지 (unload 방지)

[generation]
max_retries = 3                         # JSON 파싱 실패 시 재시도 횟수
item_min    = 1
item_max    = 2

[game]
dice_sides        = 20
checkpoint_turns  = [3, 6, 9, 12]       # 체크포인트 이벤트 순번

[kg]
bfs_depth            = 1
max_context_tokens   = 1000             # KG 컨텍스트 부분 상한
prompt_input_budget  = 2000             # 전체 입력 토큰 예산
```

환경변수로도 오버라이드 가능하게 설계한다:
```
LLM_BACKEND=ollama
LLM_BASE_URL=http://localhost:11434
LLM_MODEL=gemma4:26b
```

백엔드 교체 시 `config.toml`의 `backend`와 `base_url`만 변경하면 된다. 모델 교체도 마찬가지.

### 7.6 향후 llama.cpp 마이그레이션 대비

**교체 트리거** — 아래 조건 중 하나 이상 해당되면 llama.cpp 교체를 고려:
- 응답 latency가 게임 루프에 지장을 줄 수준일 때 (저수준 최적화 필요)
- GGUF quantization 레벨을 직접 제어해야 할 때
- Ollama overhead(모델 로딩 방식, KV cache 관리 등)가 병목일 때

**지금부터 지켜야 할 규칙** — 마이그레이션 시 변경 범위 최소화를 위해:

- `LLMBackend` 구현체만 교체하면 나머지 코드는 손대지 않아도 되도록 의존성 방향 단방향 유지
- 사용 모델은 **GGUF 생태계 호환 우선** 선택 (Gemma 4 26B는 GGUF 네이티브 지원 → 교체 시 동일 모델 그대로 사용 가능)
- Ollama의 자동 컨텍스트 관리에 의존하지 말고, 메시지 히스토리를 **애플리케이션에서 직접 관리**
- 모델별 프롬프트 템플릿도 config로 분리 → 백엔드 교체 시 템플릿만 교체

---

## 8. 전투 시스템

- **컨셉**: 던전 JRPG 느낌의 턴제 전투
- **AI 개입**: 최소화 (결정론적 로직으로 처리)
- **제약**:
  - 턴당 행동은 **하나만** (특성에 의해 제한)
  - 스킬 기반 전투

---

## 9. 시스템 설계 (UML 기반)

### 9.1 클래스 구조

```
         ┌──────────┐                ┌──────────┐         ┌──────────┐
         │  Entity  │                │  Skill   │         │   Item   │
         └─────┬────┘                └─────┬────┘         └─────┬────┘
               △                           △                    △
        ┌──────┴──────┐              ┌─────┼─────┐      ┌──────┴──────┐
        │             │              │     │     │      │             │
   ┌────┴───┐   ┌─────┴───┐        ┌─┴─┐ ┌─┴─┐ ┌─┴─┐  ┌──────┐  ┌──────┐
   │ Player │   │ Monster │        │ a │ │ b │ │ c │  │Weapon│  │ ...  │
   └────┬───┘   └─────────┘        └───┘ └───┘ └───┘  └──────┘  └──────┘
        │ has (inventory)
        ◇──────────────► Item
```

- **Entity (추상)**: 체력, 공격력, 특성 등 공통 속성
  - **Player**: 인벤토리(Item 리스트) 보유
  - **Monster**: 드롭 아이템 목록 보유 (KG 엣지로 관리)
- **Skill (추상)**: 스킬 인터페이스 (a, b, c... 상속)
- **Item (추상)**: 아이템 인터페이스
  - Weapon, Armor, Consumable, KeyItem 등으로 상속
- Entity ◇── Skill: aggregation (Entity가 Skill을 보유)
- Player ◇── Item: aggregation (인벤토리)

### 9.2 특성 (Trait)
- 턴당 행동은 하나만 가능하게 제약
- 향후 특성으로 행동 가짓수 조정 가능하게 확장

---

## 10. DEMO 게임 계획

**목표**: 이벤트 + 아이템 생성 파이프라인, KG 기록/쿼리가 정상 동작하는지 검증

**범위**
- 그래픽 없음 / 텍스트만 출력
- 게임 루프: 주사위 → KG 쿼리 → LLM 호출 → 이벤트/아이템 출력 → KG 업데이트
- 전투, UI, 밸런싱은 DEMO 범위 외

**성공 기준**
- 주사위 Roll 값에 따라 이벤트가 일관성 있게 생성되는가
- LLM이 이벤트 컨텍스트에 맞는 아이템을 함께 생성하는가
- KG 컨텍스트가 프롬프트에 정상 주입되어 중복/모순 없는 생성이 이루어지는가
- 필수 체크포인트 타이밍이 정상 작동하는가 (4회 전환점 도달 시 보스전 진입)
- LLM 호출 latency가 플레이에 지장을 주지 않는가

---

## 11. 향후 확장 / 여유 작업

시간이 남으면 시도:

- **ASCII 아트**: 몬스터/배경을 ASCII 아트로 렌더링
- **세계관 확장**: 중세 판타지 외 다른 세팅
- **엔딩 분기**: 현재는 단일 엔딩, 추후 선택지 기반 분기 엔딩
- **세이브/로드**: 게임 상태 직렬화

---

## 12. 열린 질문 / 결정 필요 사항

**결정 완료**
- [x] LLM 백엔드: 초기 Ollama, 필요 시 llama.cpp 마이그레이션 (→ 섹션 7 참고)
- [x] 초기 모델: **`gemma4:26b`** (GGUF 네이티브, 128K context, MoE 구조)
- [x] 기준 개발 머신: RTX 4070 Ti Super (16GB VRAM) + DDR5 64GB
- [x] Quantization: Q4_K_M 권장
- [x] 실운용 컨텍스트: **4,096 토큰** (KV cache 부담 최소화)
- [x] 프롬프트 입력 토큰 예산: **~2,000 토큰** (KG 부분은 ~1,000 토큰 이내)
- [x] Ollama `keep_alive`: **-1** (세션 동안 모델 유지, 재로딩 비용 제거)
- [x] LLM JSON 출력 강제: JSON Schema 기반, 애플리케이션 레이어에서 검증
- [x] 설정 외부화: `config.toml` + 환경변수 오버라이드
- [x] 주사위 스펙: **d20**
- [x] 이벤트 분류: **전투 이벤트 / 비전투 이벤트** 이분
- [x] 체크포인트 이벤트: **AI 생성, 타이밍 [3, 6, 9, 12]번째 이벤트 고정**
- [x] 이벤트 반복 횟수: **총 12회 + 보스전**
- [x] 아이템 생성 개수: 이벤트당 **1~2개** (최소 1개 보장)
- [x] KG 구현체: **networkx `DiGraph`** (v1 인메모리)
- [x] KG 저장 정책: **스토리 요소만 영속**(Item/Monster/Location/Effect), 이벤트는 휘발
- [x] KG 컨텍스트 주입: **토큰 비용 중점** — BFS 1-hop 기본, 요약 문자열 주입
- [x] Fallback 이벤트 풀: **운용하지 않음** (재시도만으로 처리)
- [x] 파싱 실패 재시도 횟수: **3회**

**보류 (현 단계에서 고려 X)**
- CLI 인터페이스 프레임워크 (stdin/stdout vs FTXUI) → DEMO는 기본 stdin/stdout로 진행, 추후 결정
