# Inventário de game_data/

Build de referência: Steam depot 985811, manifest 8222192023058938550 (19 jul 2022).
Build anterior (736 KOM "V.1.0", documentada antes) foi substituída: não há mais V.1.0 em game_data/.

## Extensões (contagem, recursivo)
kom 476 · mp3 130 · dll 21 · wmv 20 · stg 3 · txt 3 · ttf 3 · exe 2 · otf 2 · png 1 · ini 1 · ico 1 · kfx 1 · dds 1 · wav 1 · org 1

## Pastas (tamanho)
Texture 2.3G · ResSet 1.4G · Model 862M · Stage 443M · Sound 254M · Motion 156M · Music 360M
(Não existe pasta Character/ nesta build: os personagens estão em ResSet/Char_*.kom e Model/model_*.kom.)

## KOM: versões e pastas
- 476 KOM, todos com magic `KOG GC TEAM MASSFILE V.0.3.` (27 bytes). Nenhuma mistura de versões.
- Distribuição: ResSet 220 · Texture 143 (+11 anim, 8 particle, 2 particle/Event_Resource) · Model 30 · Motion 22 · Sound 21 · Stage 13 (+2 Fan_Map, 1 AI, 1 MiniGame, 1 UI) · raiz 1 (images.kom).
- Flag 1 em todos.

## Formato (medido, V.0.3)
- 0x00: magic de 27 bytes, zeros até 0x33 (52 bytes de cabeçalho).
- 0x34: uint32 contagem de entradas. 0x38: uint32 flag (1).
- 0x3C: uint32 file_time. 0x40: uint32 adler do índice. 0x44: uint32 header_size.
- 0x48: índice XML em claro `<Files><File Name Size CompressedSize Checksum FileTime Algorithm/>`.
- Após o XML: dados sequenciais, cada um um stream zlib de CompressedSize bytes.
- Checksum do XML = adler32 do stream compactado (verificado: 100% das entradas testadas).
- Algorithm = 0 em todas as entradas testadas. Algorithm 2/3 não apareceu.
- Ramo V.0.2 (tabela fixa de 72 bytes) está implementado no script mas não testado: sem amostra.

## Ferramenta
- tools/kom_extract.py (reescrito): `python -I tools/kom_extract.py <kom> [--out DIR] [--list]`. Padrão de saída: extracted/<nome_kom>/.

## Extração feita (amostra, 6 KOM)
| KOM | Entradas | Extraídas | Extensões |
|---|---|---|---|
| Stage/DramaScript.kom | 343 | 343 | .lua |
| Stage/AI/ai.kom | 792 | 792 | .lua 791, .stg 1 |
| Texture/loading.kom | 24 | 24 | .dds |
| Model/model_face.kom | 338 | 338 | .dds 296, .p3m 42 |
| ResSet/Char_Uno1.kom | 160 | 160 | .wav 73, .frm 72, .dds 13, .p3m 2 |
| images.kom (raiz) | 26 | 26 | .bmp |
Total: 1683 arquivos, 66 MB em extracted/. Checksum OK em todas as entradas extraídas.
Demais 470 KOM não extraídos (não estava no escopo da amostra).

## Conteúdo em claro (verificado nos 16 primeiros bytes)
- .p3m: "Perfact 3D Model (Ver 0.5)" — em claro.
- .frm: "Frm Ver 1.1" — em claro.
- .dds: "DDS |" — em claro.
- .bmp: "BM" — em claro.
- .wav: "RIFF...WAVE" — em claro.
- .lua e .stg: NÃO estão em claro (bytes aleatórios, ex. DungeonDrama102_1.lua começa com 9c 38 0d 0a; Balloon_Pattern.stg começa com 54 64 2d 2d). Há uma segunda camada de cifra nos scripts, fora do KOM. Não investigado (fora do escopo; a chave possivelmente está em game_data/key_str.stg, também não verificado).

## Caminhos de referência
- Modelo de personagem: extracted/Char_Uno1/Uno1_speical4.p3m (343480 bytes, em claro).
- Textura: extracted/Char_Uno1/character_19.dds (DDS, 4224 bytes). O vínculo p3m → dds não foi confirmado (o .p3m não contém nomes de textura em texto).
- Cenário: extracted/DramaScript/DungeonDrama102_1.lua (cifrado, ver acima); cenários de mapa .stg estão em Stage/*.kom (ex.: Stage/Fan_Map/fan_map.kom), não extraídos.

## Próximos passos
- Decifrar .lua/.stg (camada extra de cifra) para ter scripts de cenário legíveis.
- Parsear o .p3m (cabeçalho "Perfact 3D Model") para achar o nome da textura e a geometria.
- Extrair o restante dos KOM se a amostra for validada.
