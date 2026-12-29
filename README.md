# Bass Audio Tools — Cardputer ADV

Fork independente do [Guitar Audio Tools](https://github.com/vlastimilcerveny34/guitar-audio-tools), adaptado para o contrabaixo elétrico de **4 cordas**. Interface em português do Brasil (rótulos ASCII no LCD), com o microfone integrado do M5Stack Cardputer ADV (ES8311). Não precisa de módulo de áudio adicional. Use um amplificador de baixo em volume moderado para o microfone captar bem a fundamental grave; o conector de fone do ADV não é entrada de linha.

## Aplicativos

| Tela | Função |
|---|---|
| Afinador | Corda solta, harmônico da 12ª casa e cromático |
| Afinador 4 cordas | Medição simultânea E/A/D/G, calibração individual |
| Metrônomo | Click, acentos, compasso e tap tempo |
| BPM | Estimação de andamento pelo microfone ou tap |
| Arpejos | Notas do acorde no braço de 4 cordas, casas 0–12 / 12–24 |
| Escalas | Mapas de pentatônicas, blues, maior, menor e modos |
| Gravador | WAV mono no microSD; ouvir, nomear e excluir |
| Oitavas | Compara corda solta ou harmônico com nota pressionada na 12ª casa |
| Espectro | 16 barras (a partir de 30 Hz), ou 1/3 de oitava |
| Decibelímetro | Nível sonoro, ponderação A/Z, média e extremos; requer calibração |
| Teste de mic | Nível, forma de onda, frequência e diagnóstico de ganho |

## Afinação

| Corda | Solta | Harmônico 12ª casa |
|---|---:|---:|
| 4 — E (Mi) | E1 41,20 Hz | E2 82,41 Hz |
| 3 — A (Lá) | A1 55,00 Hz | A2 110,00 Hz |
| 2 — D (Ré) | D2 73,42 Hz | D3 146,83 Hz |
| 1 — G (Sol) | G2 98,00 Hz | G3 196,00 Hz |

No afinador, **Enter/m** alterna SOLTA → HARM.12 → CROMÁTICO. Use , / para alterar a referência A4, ; . para o ganho de microfone. Toque uma corda por vez e deixe soar. A leitura por harmônico usa explicitamente a frequência dobrada, não uma afinação de guitarra. O afinador polifônico é complementar; para precisão, confirme uma corda de cada vez. A calibração polifônica inicia em zero (não usa os valores medidos na guitarra do autor original); afine as quatro cordas individualmente antes de calibrar com c.

### Regulagem de oitavas

1. Afine a corda; toque-a solta **ou** seu harmônico na 12ª casa.
2. Aguarde a leitura; silencie a corda e toque a mesma corda pressionada na 12ª casa, com força normal.
3. Se a nota pressionada está aguda, mova o carrinho da ponte para longe do braço. Se está grave, aproxime-o do braço. Afine novamente e repita.
4. Enter repete a leitura; r limpa as quatro medições.

### Navegação

, / navega; Enter abre; h ajuda; Esc volta. Em Arpejos, digite a cifra (ex.: Am7, C9, F#m); laranja indica tônica, verde as demais notas do acorde. Use , e / para mudar a região do braço. São mapas de notas para tocar sequencialmente, não desenhos de acordes de guitarra. Escalas: a–g escolhe a tônica, #/b altera acidentes, , / escolhe escala, ; . muda a região do braço.

## Compilar e testar

Requisitos: Python e PlatformIO. O alvo principal é o ADV. Mantém-se o Arduino ESP32 3.2.0 fixado pelo upstream por causa da captura de microfone com o codec ES8311.

```sh
pio run -e cardputer
pio test -e native
```

A aplicação é gerada em `.pio/build/cardputer/firmware.bin`; não confunda com uma imagem de flash completa. Faça backup do firmware atual antes de instalar. A instalação física e a resposta do microfone ao E1 devem ser verificadas em um ADV real. A saída de fone não é entrada de instrumento.

## Estado e créditos

Versão 0.1.0-bass. Base MIT: Vlastimil Červený, commit `1862a7acb3b8e01cf8417ef0eee4c16c3ddfa486`. Preservamos a licença e atribuição originais. A adaptação altera afinação, algoritmos e telas de baixo, idioma, armazenamento independente de preferências e testes. O código de áudio original permanece como referência. Não é uma versão oficial do upstream.

As prévias em `docs/previews` são representações das telas com dados ilustrativos, não capturas de um dispositivo real.

## Galeria

![Prévia das telas do menu e afinadores](docs/previews/galeria-1.png)

![Prévia das demais ferramentas](docs/previews/galeria-2.png)

## Validação desta versão

- 81 testes de DSP no computador, sem falhas, incluindo E1, os quatro harmônicos, calibração e mapas de arpejos.
- Build PlatformIO para `cardputer` concluído: 41.216 bytes de RAM estática (12,6% da região reportada), 807.226 bytes de flash (24,2% da partição). Memória dinâmica, captura real, SD e áudio ainda precisam de ensaio no dispositivo.
