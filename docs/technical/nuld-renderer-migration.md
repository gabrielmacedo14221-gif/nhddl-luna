# Plano técnico: renderizador NULD para a interface LUNA

## Objetivo

Manter o backend funcional do LUNA e reconstruir a camada de apresentação para que a interface continue com a identidade visual do LUNA, mas use uma estratégia de renderização nativa em 1280x720 no modo 720p, inspirada no renderizador do NULD.

OPL foi consultado apenas como referência conceitual e não faz parte desta implementação.

## Resoluções desejadas

| Modo | Saída | Renderizador |
|---|---:|---|
| 480i NTSC/PAL | 640x448 / 640x512 | LUNA/GSKit atual |
| 480p | 640x448 | LUNA/GSKit atual |
| 720p | 1280x720 | Novo renderizador HD |

O modo widescreen é automático e exclusivo do 720p. Não deve existir opção separada de widescreen.

## Auditoria do NULD

Revisão do upstream `danielnuld/nuld`, branch `master`, commit analisado em 2027-01-01: `1fe050298b79bac9f7a8cff3db7996a7141687ea`.

Arquivos centrais:
- `src/gfx.h`: contrato do renderizador, canvas fixo de 1280x720 e API de desenho.
- `src/gfx.c`: configuração do GS, buffers, alocador de VRAM, primitivas, texturas, fontes, sincronização e troca de modo.

Comportamento confirmado no código:
- O canvas e os framebuffers permanecem em 1280x720.
- O modo 720p apresenta a imagem em 1280x720, com coordenadas 1:1.
- No modo CRT, NTSC usa 448 linhas de saída e PAL usa 512. A função central `xyz16()` converte Y de 720 para a altura de saída; `gfx_scissor()` aplica a mesma conversão ao recorte.
- A conversão para CRT é vertical; o código mantém X no espaço lógico de 1280. A saída analógica usa a configuração de display própria do GS.
- Os buffers principais são CT16 e duplos. A altura de alocação é arredondada para 768 linhas, respeitando páginas de 64 linhas do GS.
- O NULD não mantém um Z-buffer de tela inteira. `gfx_mesh()` reserva um alvo CT16 de 64x64 e um Z16 de 64x64 para seus pequenos modelos.
- Imagens grandes podem ser enviadas em faixas para um slot temporário de VRAM; fontes e ícones ficam em atlases.
- O motor controla diretamente GIF/DMA/GS usando primitivas de baixo nível do PS2SDK, sem depender do pipeline GSKit para cada desenho.

### Orçamento de VRAM do NULD

Para cada framebuffer CT16, a alocação arredondada é 1280 x 768 x 2 bytes = 1.966.080 bytes (1,875 MiB). Dois buffers ocupam 3,75 MiB. Em 4 MiB de VRAM restam cerca de 256 KiB para atlas, slot de transferência, CLUTs e alvos pequenos.

Esse orçamento é deliberado e explica por que não se pode adicionar um Z-buffer de tela inteira ou carregar todas as texturas do LUNA sem redesenhar a política de memória.

## Auditoria do LUNA nesta branch

Arquivos centrais:
- `src/ui/gui.c`: inicialização do GSKit, modo de vídeo, framebuffers e ciclo da interface.
- `src/ui/graphics.c` e `include/ui/graphics.h`: fontes, ícones, logos, atlas e primitives visuais.
- `src/display.c` e `include/display.h`: seleção e persistência do modo de vídeo.
- Módulos em `src/ui/`: vistas, cubos, fundos, órbitas, capas, menus, transições, vidro, efeitos e animações.

O caminho 720p atual do LUNA configura `gsGlobal->Width = 640` e `Height = 360`, usa CT24, Z16 e double buffering do GSKit. Isso produz a temporização 720p, mas a área de desenho é 640x360 e não corresponde ao canvas nativo 1280x720 do NULD.

O LUNA também reserva VRAM para fontes e mantém texturas dinâmicas/caches, além de utilizar operações GSKit e estado de profundidade em vários módulos. A API NULD não é uma substituição direta: seus comentários e contrato refletem outro orçamento de memória e outro modelo de desenho.

## Arquitetura de migração

### Princípio

O backend do LUNA continua responsável por descoberta de jogos, configurações, dispositivos, armazenamento, Neutrino, inicialização e lançamento. O novo caminho deve ser limitado à apresentação e à tradução dos comandos gráficos.

### Dois caminhos de apresentação

1. **480i e 480p:** preservar o caminho GSKit atual do LUNA, sem escala widescreen e sem alterar o comportamento comprovado.
2. **720p:** ativar o novo renderizador HD de 1280x720, com framebuffer CT16 e API de desenho própria baseada no modelo NULD.

A escolha é determinada exclusivamente pelo modo de vídeo. A tela, os estados, a navegação, os dados de jogos e as ações continuam pertencendo ao LUNA.

### Camada de compatibilidade necessária

Antes de migrar telas, definir uma API de desenho que represente as necessidades reais do LUNA:
- primitivas planas, gradientes, linhas, polígonos e recortes;
- quads texturizados, atlas, fontes, ícones e capas;
- transparência, composição, filtros e efeitos;
- transições e animações;
- caminhos específicos para geometria 3D.

Os módulos de interface deverão emitir comandos para essa API, em vez de depender diretamente de chamadas GSKit ou de estado global do GS.

### Tratamento dos efeitos 3D

Não assumir que o alvo 64x64 do NULD substitui o renderizador 3D do LUNA. Os cubos de vidro, reflexos, profundidade, seleção e cenas 3D precisam de uma solução própria. Cada efeito será classificado como:
- 2D/quad texturizado;
- geometria 3D que pode ser redesenhada sem Z-buffer global;
- geometria que exige alvo/Z temporário;
- efeito que pode ser pré-renderizado ou convertido em atlas.

A aparência do LUNA deve ser preservada; remover um efeito para caber na VRAM não é uma otimização aceitável sem uma alternativa visual equivalente.

## Etapas de implementação

1. **Congelar o contrato:** documentar o estado atual, preservar a branch `luna` e impedir regressões em 480i/480p.
2. **Prova de vídeo isolada:** em um executável de teste, inicializar saída 720p, alocar dois buffers CT16 de 1280x720 e desenhar padrões 1:1, sem ainda carregar a interface ou os assets do LUNA.
3. **Prova de memória:** implementar alocador de VRAM com limites, medir buffers, atlas, texturas temporárias e alvos 3D. Falha de alocação deve ser detectada, nunca sobrepor regiões.
4. **API gráfica HD:** portar somente as primitivas necessárias e criar testes de coordenadas, UVs, clipping, transparência, fontes e transferência por bandas.
5. **Migração de telas:** começar por splash/configurações/lista simples; depois menus, capas, grade/orbit, fundos e transições.
6. **Migração dos efeitos LUNA:** cubos, vidro, nebulosas, órbitas e animações com verificação visual de equivalência.
7. **Integração com o backend:** reutilizar os dados, estados, navegação e ações já existentes no LUNA.
8. **Validação:** CI de compilação, testes de memória/coordenadas, execução no PS2 em 480i, 480p e 720p, fotos das mesmas telas e medição de desempenho.

## Critérios de aceite

- 480i e 480p continuam em 4:3 e usam o caminho gráfico LUNA existente.
- 720p produz saída nativa 1280x720, sem opção adicional de widescreen.
- Textos, capas, ícones, painéis e texturas não sofrem dupla escala nem alteram UVs.
- Cubos, vidro, fundo, nebulosas, efeitos e transições do LUNA permanecem visualmente reconhecíveis.
- Não há sobreposição de alocações de VRAM, flicker, tearing ou perda de funcionalidades.
- A compilação CI é necessária, mas a conclusão depende também de teste no hardware real.

## Observação de escopo

Esta auditoria não declara o novo renderizador implementado. Ela registra as diferenças estruturais confirmadas e estabelece a arquitetura necessária para fazer a migração sem repetir a correção de proporção por primitiva que causou os defeitos visuais anteriores.
