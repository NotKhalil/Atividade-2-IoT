# Monitoramento de Qualidade do Ar com MQTT

Prova de conceito desenvolvida para a disciplina **Internet das Coisas**, da Universidade Federal de Goiás. O projeto demonstra uma comunicação MQTT simples entre dois dispositivos ESP32 simulados no Wokwi:

- um **publisher**, responsável pela leitura dos sensores e publicação dos dados;
- um **subscriber**, responsável pelo recebimento das mensagens e apresentação dos valores em um display ILI9341;
- um **broker HiveMQ Cloud**, responsável por intermediar a comunicação.

A simulação evolui o planejamento da Atividade 1, mas não reproduz a arquitetura original de forma 1:1. As substituições foram feitas por limitações dos componentes disponíveis no Wokwi e pelo escopo didático da atividade.

## Arquitetura

![Arquitetura da simulação](docs/diagrama_arquitetura_simulacao.png)

Fluxo resumido:

```text
DHT22 + sensor de gás MQ2
            |
            v
      ESP32 Publisher
            |
       MQTT sobre TLS
            |
            v
       HiveMQ Cloud
            |
            v
     ESP32 Subscriber
            |
            v
       Display ILI9341
```

## Relação com o projeto original

| Aspecto | Planejamento original | Prova de conceito |
|---|---|---|
| Sensores | SCD41, ENS160 e PMS5003 | DHT22 e sensor de gás MQ2 do Wokwi |
| Medições | CO2, TVOC, PM1.0, PM2.5, PM10, temperatura e umidade | Temperatura, umidade e estado digital de gás |
| Plataforma | ThingsBoard Community Edition com PostgreSQL | HiveMQ Cloud |
| Visualização | Dashboard Web ou Mobile | Display ILI9341 em um ESP32 subscriber |
| Armazenamento | Histórico em banco de dados | Não implementado na POC |
| Frequência | Um minuto | Cinco segundos para facilitar a demonstração |
| Alertas | Regras e alertas na plataforma | Estado `SAFE` ou `UNSAFE` exibido no display |

O tópico `INF01/co2` foi mantido por associação com o parâmetro previsto no projeto original. Entretanto, seu payload não representa uma concentração real de CO2 em ppm. Ele contém somente `SAFE` ou `UNSAFE`, de acordo com a saída digital do sensor de gás simulado.

## Componentes

### Publisher

- ESP32 DevKitC V4;
- DHT22 conectado ao GPIO 18;
- sensor de gás MQ2 com saída digital conectada ao GPIO 27;
- Wi-Fi virtual `Wokwi-GUEST`;
- biblioteca `DHTesp`;
- biblioteca `PubSubClient`;
- cliente TLS `WiFiClientSecure`.

### Subscriber

- ESP32 DevKit V1;
- display ILI9341 conectado por SPI;
- Wi-Fi virtual `Wokwi-GUEST`;
- biblioteca `PubSubClient`;
- bibliotecas `Adafruit GFX` e `Adafruit ILI9341`;
- cliente TLS `WiFiClientSecure`.

### Broker

- HiveMQ Cloud;
- porta 8883;
- autenticação com usuário e senha;
- comunicação MQTT sobre TLS.

## Tópicos MQTT

| Tópico | Publisher | Subscriber | Payload | Unidade ou significado |
|---|---|---|---|---|
| `INF01/temp` | ESP32 dos sensores | ESP32 do display | texto decimal, por exemplo `24.0` | graus Celsius |
| `INF01/umid` | ESP32 dos sensores | ESP32 do display | texto decimal, por exemplo `40.0` | umidade relativa em porcentagem |
| `INF01/co2` | ESP32 dos sensores | ESP32 do display | `SAFE` ou `UNSAFE` | estado digital do sensor de gás |

Configurações utilizadas:

- **QoS:** 0;
- **retain:** desativado;
- **frequência de publicação:** 5 segundos;
- **keep-alive:** 60 segundos;
- **client ID do publisher:** `esp32-INF01-publisher`;
- **client ID do subscriber:** `esp32-INF01-subscriber`.

## Funcionamento

1. O publisher conecta-se ao Wi-Fi virtual do Wokwi.
2. O publisher estabelece uma conexão TLS com o HiveMQ Cloud.
3. O DHT22 fornece temperatura e umidade.
4. A saída digital do MQ2 é convertida em `SAFE` ou `UNSAFE`.
5. O publisher envia as três mensagens nos respectivos tópicos a cada cinco segundos.
6. O broker encaminha as mensagens ao subscriber inscrito nos tópicos.
7. A função de callback do subscriber identifica o tópico recebido e atualiza a área correspondente do display.
8. A chamada frequente a `mqtt.loop()` mantém a conexão ativa e processa as mensagens recebidas.

## Como executar no Wokwi

### 1. Configurar o HiveMQ Cloud

Crie duas credenciais MQTT:

- uma com permissão de **publish** em `INF01/#`;
- outra com permissão de **subscribe** em `INF01/#`.

A senha real não deve ser enviada ao GitHub. Nos dois arquivos `sketch.ino`, substitua:

```cpp
const char* MQTT_PASSWORD = "SUA_SENHA";
```

pela senha correspondente ao cliente.

### 2. Executar o publisher

1. Crie um projeto ESP32 no Wokwi.
2. Copie os arquivos da pasta `publisher/`.
3. Instale as bibliotecas listadas em `publisher/libraries.txt`.
4. Ajuste a senha MQTT.
5. Inicie a simulação e acompanhe o monitor serial.

### 3. Executar o subscriber

1. Crie outro projeto ESP32 no Wokwi.
2. Copie os arquivos da pasta `subscriber/`.
3. Instale as bibliotecas listadas em `subscriber/libraries.txt`.
4. Ajuste a senha MQTT.
5. Inicie a simulação e aguarde a atualização do display.

Como as mensagens não são retidas, o subscriber receberá os valores na próxima publicação do publisher, em até aproximadamente cinco segundos.

## Segurança

A POC utiliza a porta 8883 e cifra o tráfego com TLS. Entretanto, os códigos chamam:

```cpp
wifiClient.setInsecure();
```

Essa opção desativa a validação do certificado do broker. Ela simplifica a simulação, mas não deve ser utilizada em produção. Uma implementação real deve carregar a autoridade certificadora adequada e validar a identidade do servidor.

Também não se deve armazenar senhas reais em um repositório público. Para uma evolução do projeto, as credenciais podem ser separadas em um arquivo local ignorado pelo Git.

## Limitações

- o MQ2 não mede CO2 diretamente;
- `INF01/co2` contém um estado, e não ppm;
- o limiar digital de 4,593 V é apenas uma configuração didática do simulador;
- não há armazenamento histórico;
- não há dashboard Web ou Mobile;
- não há notificações externas;
- os sensores da arquitetura original não foram reproduzidos integralmente;
- o ambiente de rede e os dispositivos são virtuais.

## Integração futura com AWS

Uma evolução possível consiste em substituir o HiveMQ Cloud pelo AWS IoT Core:

1. cadastrar o dispositivo publisher como uma entidade IoT;
2. gerar certificado e chave privada do dispositivo;
3. remover `setInsecure()` e configurar autenticação mútua por certificado;
4. manter ou reorganizar os tópicos MQTT;
5. utilizar regras de roteamento para encaminhar as mensagens a armazenamento e processamento;
6. criar alertas para valores considerados inseguros;
7. disponibilizar os dados em um dashboard Web ou Mobile;
8. manter o ESP32 subscriber como visualização local opcional.

## Estrutura do repositório

```text
.
├── README.md
├── docs
│   ├── Atividade_2_Comunicacao_MQTT.pdf
│   ├── Atividade_2_Comunicacao_MQTT.docx
│   ├── diagrama_arquitetura_simulacao.png
│   └── diagrama_arquitetura_simulacao.svg
├── publisher
│   ├── diagram.json
│   ├── libraries.txt
│   └── sketch.ino
└── subscriber
    ├── diagram.json
    ├── libraries.txt
    └── sketch.ino
```

## Autores

- Khalil Alves Motta
- Wilson Maranhão Ramos Filho
- Lourenço Tabosa Paniago
- Higor Ferreira Silva
