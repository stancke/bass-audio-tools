# Arquitetura

O projeto usa PlatformIO, Arduino ESP32 3.2.0 e M5Cardputer. O ADV possui codec ES8311, tela de 240×135, teclado e microSD. A camada `src/hw` isola componentes e a variante original StickS3, que não faz parte da validação desta versão.

- `src/main.cpp` controla o ciclo de vida dos aplicativos, teclas, ajuda e desenho do LCD. Cada aplicativo tem entrada, saída, processamento de áudio e desenho.
- `src/launcher.cpp` lista as 11 ferramentas, com ícones e seleção persistente.
- `src/services/audio_in.cpp` captura PCM mono, entrega blocos por buffer FreeRTOS e mede a taxa efetiva; não bloqueia no callback. Apenas o app ativo usa microfone.
- `src/services/settings.cpp` grava preferências em NVS no namespace independente `basstools`. Nenhuma calibração de guitarra é transferida.
- `src/services/storage.cpp` gerencia WAVs gravados. O microSD é utilizado para gravação no ADV.
- `lib/dsp/src` é C++ portátil e independente da interface: níveis RMS, pitch YIN, notas, suavização, decimação FIR, Goertzel, FFT, detecção de pulsos e andamento, teoria musical e WAV.
- O modelo do baixo tem quatro cordas (MIDI 28, 33, 38, 43). O afinador usa busca desde 30 Hz, janela de 1536 amostras e atualização a cada 1024 amostras a 16 kHz. Uma comparação adicional de periodicidade reduz falsas oitavas quando o segundo harmônico domina a fundamental. Harmônicos puros são tratados pelo modo explícito HARM.12.
- O módulo de oitavas mede a frequência estável antes e depois da referência (corda solta ou harmônico), e calcula a diferença em cents.
- O afinador simultâneo usa quatro alvos e seus segundos harmônicos, sem offsets de guitarra. O usuário pode calibrar com três medições após afinação individual.
- Escalas e arpejos usam o mapa real E1–A1–D2–G2, casas 0–24; o mapa de arpejos mostra todas as notas do acorde por região em vez de shapes de seis cordas.
- O espectro de barras cobre a região grave desde 30 Hz; a resolução é limitada pelo FFT e a acústica do microfone.
- `test/test_dsp` cobre os algoritmos portáteis e regressões sintéticas de baixo. Testes de computador não garantem a captação física no ESP32.

O código original está preservado no histórico Git. A validação real deve incluir cordas abertas, harmônicos da 12ª, desafinação de ambas as direções, corda não tocada no afinador simultâneo e gravador SD.
