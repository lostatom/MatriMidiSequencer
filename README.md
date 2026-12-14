# MatriMidiSequencer (My Dream Sequencer / MDS-16)

Logic Pro 및 macOS용 **모듈라 신디사이저 스타일 16스텝 아날로그 MIDI 시퀀서** 플러그인(Audio Unit MIDI FX `aumi` + Standalone)입니다.

> Modular synthesizer-style 16-step analog MIDI sequencer AU MIDI FX (`aumi`) & Standalone plugin for Logic Pro and macOS (C++20 / JUCE 8).

## 주요 기능
- **16스텝 아날로그 시퀀서**: 각 스텝별 `PITCH CV` 노브, `VEL / CC` 노브, `GATE` / `SLIDE` / `ACCENT` / `SKIP` 일루미네이티드 스위치
- **4개 마스터 모듈**:
  - **CLOCK**: `RUN/STOP`, `RESET`, `Host / Free` 동기화, `TEMPO (30-300 BPM)`, `RATE (1/4 ~ 1/32, Triplet, Dotted)`, `SWING (50% ~ 75%)`
  - **SEQUENCE**: `FWD / REV / PEND / RAND / DRUNK` 방향, `START / END` 루프 범위, `GATE LEN`
  - **QUANTIZER**: 12개 스케일(Chromatic, Major, Minor, Pentatonic, Dorian, Phrygian, Hirajoshi 등), `ROOT`, `OCTAVE`, `RANGE (1~3 Oct)`
  - **MOD & MIDI**: Row B 타겟(`Velocity`, `CC 74`, `CC 1`, `CC 71`, `CC 11`, `Vel + CC 74`), MIDI 채널(1~16), `MIDI IN` 모드(`Transpose`, `Gate+Trans`, `Thru`, `Ignore`), `GLIDE CC 65`
- **더블 클릭 키보드 직접 입력**:
  - 모든 스텝 피치(`C3 = MIDI 60` 기준 음이름 `C3`, `F#2`, `Bb3`, MIDI 번호 `60`, 상대 반음 `+7`/`-5`, 한글 두벌식 `ㅊ/ㅇ/ㄷ/ㄹ/ㅎ/ㅁ/ㅠ` 폴백 지원) 및 마스터/스텝 수치 박스를 더블 클릭해 키보드로 입력 후 `Enter`로 즉시 반영
- **8슬롯 멀티 패턴 뱅크 (`P1`–`P8`)**:
  - `P1`–`P8` 패턴 전환(전환 시 자동 저장), `SAVE`, `COPY`, `PASTE`, `CLR`, 8개 팩토리 프리셋, Logic Pro `Active Pattern` 트랙 오토메이션 및 `.logicx` 프로젝트 상태 저장 지원
- **패치 베이 & 유틸리티**: 5개 실시간 LED 패치 잭(`CLK`, `GATE`, `CV A`, `CV B`, `MIDI`), OLED 상태창, `RND P`, `RND G`, `MUT`, `<< / >>`, `PANIC`

## Logic Pro에서 사용하기
1. Logic Pro에서 **소프트웨어 악기(Software Instrument)** 트랙을 생성하고 원하는 신디사이저(예: Retro Synth, Alchemy, ES2 등)를 로드합니다.
2. 채널 스트립의 **MIDI FX** 슬롯을 클릭합니다.
3. **Audio Units > Choon Works > My Dream Sequencer**를 선택합니다.
4. Logic Pro의 재생(Space)을 누르면 프로젝트 템포와 PPQ에 맞춰 시퀀서가 동기화되어 연주됩니다.

## 빌드 및 검증
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/SequencerTests
auval -v aumi Mds6 Chwk
```
