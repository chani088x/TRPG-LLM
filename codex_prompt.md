# 작업 지시: TRPG AI 컴포넌트 스캐폴딩 생성

## 배경

LLM 기반 CLI TRPG 프로젝트의 **AI 컴포넌트** (이벤트 생성, Knowledge Graph, LLM 백엔드)를 스캐폴딩 수준으로 구현한다. 게임 본체(전투, UI, 게임 루프 전체)는 다른 팀원이 담당하므로 이 작업 범위에 포함되지 않는다.

## 절대 기준 문서

첨부된 **`TRPG_계획서.md`** 가 모든 설계 결정의 단일 출처다. 프롬프트 본문과 계획서가 충돌하면 계획서를 따른다. 계획서에 없는 내용을 임의로 추가하지 마라. 모호하면 계획서 섹션 12의 "결정 완료" 항목을 우선 참고한다.

## 만들어야 할 파일

프로젝트 루트 기준 다음 파일만 생성한다. 추가 파일을 만들지 마라.

```
.
├── config.toml
├── requirements.txt
├── demo.py
├── README.md
├── schemas/
│   └── event_item.json
├── prompts/
│   ├── system.txt
│   └── user_template.txt
├── llm/
│   ├── __init__.py
│   ├── interface.py
│   ├── ollama_backend.py
│   └── llamacpp_backend.py
├── kg/
│   ├── __init__.py
│   ├── graph.py
│   └── context.py
└── event/
    ├── __init__.py
    └── generator.py
```

각 파일의 역할은 계획서 섹션 5(이벤트), 6(KG), 7(LLM 백엔드)을 그대로 반영한다.

## 컨벤션

- **Python 3.11+** (`tomllib`, `X | None` 타입, `from __future__ import annotations` 사용)
- **타입 힌트 필수** (공개 함수 시그니처 전부)
- **외부 의존성은 `networkx`, `jsonschema` 두 개만 허용.** HTTP는 표준 라이브러리 `urllib`만 사용. OpenAI SDK, `requests`, `ollama` Python 클라이언트 등은 **사용 금지** (백엔드 추상화 유지 목적)
- Docstring은 한국어 허용
- PEP 8 준수, 포매터는 따로 돌리지 않아도 됨

## 계획서에서 반드시 지킬 핵심 제약

다음 항목은 Codex가 놓치기 쉬우니 명시한다. 상세 근거는 계획서 해당 섹션 참조.

### LLM 백엔드 (섹션 7)
- 초기 백엔드: Ollama, 모델: `gemma4:26b`
- `LLMBackend` ABC를 정의하고 `OllamaBackend`, `LlamaCppBackend`(stub)가 이를 구현
- **게임 로직 계층은 `LLMBackend` 인터페이스만 참조**. Ollama 전용 엔드포인트(`/api/pull` 등)는 초기화/설정 계층 밖으로 누출 금지
- Ollama `keep_alive = -1`, `num_ctx = 4096`
- `format` 필드에 JSON Schema 객체를 직접 전달 (Ollama의 스키마 제약 출력 기능 활용). 다만 애플리케이션에서도 **반드시 `jsonschema.validate`로 재검증**
- `LlamaCppBackend`는 `NotImplementedError` 만 던지는 stub — 인터페이스 이식성 검증용

### 이벤트 생성 (섹션 5)
- 출력은 `schemas/event_item.json`의 JSON Schema를 따르는 단일 객체
- 이벤트당 아이템 **1~2개** (`minItems=1, maxItems=2`)
- 이벤트 category: `"combat"` / `"non_combat"`, subtype: `"monster" | "discovery" | "npc" | "trap" | "rest" | "treasure"`
- 체크포인트 이벤트는 AI 생성. 타이밍만 고정: **`[3, 6, 9, 12]`번째 턴**. 해당 턴에 `is_checkpoint` 플래그를 프롬프트에 주입
- JSON 파싱/스키마 검증 실패 시 **최대 3회 재시도**. fallback 이벤트 풀은 만들지 마라. 재시도 한계 소진 시 `RuntimeError`
- 재시도 시 직전 잘못된 응답과 오류를 모델에 되돌려주는 힌트 추가 권장

### Knowledge Graph (섹션 6)
- `networkx.DiGraph` 기반
- **노드 타입: `Item`, `Monster`, `Player`, `Location`, `Effect` — 이 5개뿐. `Event` 노드는 만들지 마라**
- 허용 엣지(화이트리스트): `drops`, `has_effect`, `counters`, `has`, `found_in`, `visited` — 이외 엣지는 추가 시 `ValueError`
- BFS 1-hop 기본, `neighbors_within(node_id, depth=1)` 형태로 노출
- 컨텍스트 요약은 토큰 비용 중점: 노드당 한 줄 요약 문자열, 최신 추가 노드 우선, 문자 예산 초과 시 드롭
- `to_dict/from_dict`로 JSON 직렬화 (`nx.node_link_data/graph`) — 세이브/로드는 이 범위까지만

### 설정 (섹션 7.5)
- `config.toml`에 `[llm]`, `[generation]`, `[game]`, `[kg]`, `[paths]` 섹션 분리
- 환경변수 오버라이드(`LLM_BACKEND`, `LLM_BASE_URL`, `LLM_MODEL`)도 고려 — 단, 복잡한 설정 관리 라이브러리(pydantic-settings 등) 도입 금지. `os.environ.get`으로 필요한 것만 덮어쓰면 충분
- 모델명, base_url, 엔드포인트 경로 하드코딩 금지

### demo.py
- 12턴 루프 실행. 매 턴 d20 Roll → `EventGenerator.generate(...)` 호출 → 이벤트/아이템 출력 → KG에 결과 반영
- 시작 시 플레이어 1명 + 초기 Location 1개를 KG에 시드
- 체크포인트 턴에 `[CHECKPOINT]` 라벨 출력
- 종료 시 KG 최종 노드/엣지 개수 출력

## 만들지 말아야 할 것

- 전투 시스템, 플레이어 스탯 시스템, 몬스터 AI — **전부 게임 본체 담당자 영역**
- CLI UI 프레임워크 (FTXUI 등) — 지금은 stdin/stdout 외 고려 X
- 유닛 테스트, 통합 테스트 — 스캐폴딩 단계에서 제외
- KG v2(파일 세이브/로드 CLI), v3(SQLite 이관) — `to_dict/from_dict`까지만
- 대체 LLM 백엔드 실제 구현 (`LlamaCppBackend`는 stub으로만)
- 로깅 프레임워크, 메트릭 수집, 관측 코드 — `print`로 충분
- `Dockerfile`, CI 설정, 린터 설정 파일

## 검증 기준

Codex가 생성을 마치면 **다음이 성립해야 한다**:

1. `pip install -r requirements.txt` 이후 `python demo.py`가 예외 없이 12턴을 끝까지 실행 (Ollama가 `localhost:11434`에서 `gemma4:26b`를 서빙 중이라는 전제)
2. 각 턴 출력이 스키마에 맞는 이벤트/아이템을 포함
3. 종료 시 KG 노드 개수가 초기 2개(Player, Location)보다 커져 있음
4. `grep -r "Event" kg/` 결과에 Event 노드 관련 코드가 없음 (스토리 요소만 영속 정책)
5. `grep -r "requests\|openai\|httpx" .` 결과가 비어 있음 (의존성 제약 준수)
6. `llm/llamacpp_backend.py`는 `NotImplementedError`만 던짐

## 첫 응답 형식

Codex는 먼저 **생성할 파일 목록과 각 파일의 1줄 요약**을 출력한 뒤, 사용자 승인 없이 바로 파일 생성에 착수한다. 중간에 질문하지 마라 — 계획서에 답이 없는 부분만 TODO 주석으로 남기고 진행한다.

모든 파일 생성 후 다음 요약을 마지막으로 출력:
- 생성된 파일 개수
- 계획서 대비 구현되지 않은 사항 (있다면)
- `python demo.py` 실행 전 요구되는 수동 단계 (예: `ollama pull gemma4:26b`)
