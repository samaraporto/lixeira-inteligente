# Lixeira Inteligente - Sistema Embarcado (ESP32)

Este repositório contém o código fonte do firmware para o sistema embarcado do projeto de Lixeira Inteligente, desenvolvido para a plataforma ESP32 utilizando o framework ESP-IDF.


## Descrição do Projeto

A gestão de resíduos sólidos em centros urbanos enfrenta um grande desafio de eficiência. A coleta de lixo, baseada em rotas e horários fixos, frequentemente leva a duas situações ineficientes: caminhões esvaziando lixeiras que ainda estão vazias, desperdiçando recursos, ou, inversamente, lixeiras que transbordam, causando poluição e problemas sanitários.

Este projeto se propõe a resolver este problema através do desenvolvimento de um protótipo de lixeira inteligente, capaz de monitorar seu próprio nível de preenchimento e comunicar seu status em tempo real, viabilizando um modelo de coleta sob demanda.

A solução consiste em um sistema embarcado acoplado a uma lixeira, que opera de forma autônoma para detectar e comunicar seu estado. O hardware é composto por um microcontrolador ESP32, responsável pelo processamento e conectividade Wi-Fi, e um sensor ultrassônico HC-SR04, que mede a distância até o topo do lixo. O firmware foi desenvolvido em linguagem C utilizando o framework ESP-IDF, implementando uma lógica robusta de tripla verificação para confirmar o estado ("CHEIA" ou "OK"), evitando alarmes falsos. A comunicação é realizada via protocolo MQTT, publicando o status em um tópico específico. Uma aplicação "ponte", desenvolvida em Node.js e rodando em um contêiner Docker, se inscreve neste tópico e envia notificações para o Telegram através de um bot, completando o ciclo de alerta.

O projeto resultou em um protótipo 100% funcional, validando o conceito proposto. O dispositivo mede o nível da lixeira com sucesso, aplicando a lógica de confirmação para determinar o estado real de preenchimento. A comunicação via MQTT se mostrou eficiente, com a ESP32 publicando o status "CHEIA" ou "OK" para um broker local. A ponte MQTT-Telegram, rodando em Docker, recebeu as mensagens e enviou as notificações correspondentes para o chat do Telegram de forma instantânea. Foi demonstrado com sucesso um sistema de ponta a ponta, transformando uma lixeira comum em um nó inteligente de uma potencial rede de gestão de resíduos. 

Este trabalho demonstrou a viabilidade técnica da construção de um sistema de baixo custo para a modernização da coleta de lixo urbano. O protótipo atingiu todos os seus objetivos, provando que é possível otimizar a logística de resíduos através da tecnologia IoT.


### Principais Funcionalidades

* **Monitoramento 24/7:** Sensor ultrassônico de alta precisão mede o nível de preenchimento.
* **Conectividade Total:** Placa ESP32 com Wi-Fi envia dados via protocolo IoT (MQTT).
* **Alertas Instantâneos:** Publica o status ("CHEIA" ou "OK") para um broker MQTT, permitindo a integração com sistemas de notificação.
* **Lógica Anti-Falhas:** Sistema de tripla verificação para confirmar o estado da lixeira, evitando alarmes falsos.
* **Status Local:** Indicador visual com LED na própria lixeira para sinalizar a necessidade de coleta.

## Como Executar o Projeto

### Ferramentas Necessárias (Pré-requisitos)
* Visual Studio Code (VS Code)
* Extensão ESP-IDF para VS Code (que inclui o compilador, ferramentas e o framework).
* Hardware:
    * 1x Placa de desenvolvimento ESP32
    * 1x Sensor Ultrassônico HC-SR04
    * 1x Protoboard
    * 6x Cabos Jumper Macho-Macho

### Configuração do Ambiente
1.  **Crie um novo projeto usando o template mqtt5 da extensão ESP-IDF:**

    * Clique em "New Project"

    ![](./assets/new-project.png)

    * Dê um nome ao projeto, escolha uma pasta e clique em "Choose Template"

    ![](./assets/choose-template.png)

    * Em Extension, escolha ESP-IDF -> busque por "mqtt5" -> clique em "Create project using template mqtt5" -> na parte inferior direita, vai aparecer uma janela perguntando se você deseja ir pra a pasta do projeto, clique "yes".

![](./assets/create-project.png)

2.  **Instale os Componentes Manuais:**

    * Este repositório já contém as bibliotecas (ultrasonic e esp_idf_lib_helpers) prontas para uso dentro da pasta components.

    * Ação: Copie a pasta components inteira deste repositório para a raiz do novo projeto que você criou no passo anterior.

    * Em seguida, copie o conteúdo do arquivo main/app_main.c deste repositório e cole-o dentro do arquivo main/main.c do seu novo projeto, substituindo o código do template.

    ![](./assets/components.png)

3.  **Configure a Rede:**

    * Agora, você precisa configurar seu projeto com os dados da sua rede e os dados do broker que está rodando no container Docker.

    * Na parte inferior, tem um menu bar, clique na engrenagem (SDK Configuration Editor).

    * Navegue até `Example Connection Configuration` e insira o SSID e a senha da sua rede Wi-Fi.

    * Navegue até `Example Configuration` e configure a `Broker URL` para o endereço do computador que está rodando a ponte MQTT-Telegram (ex: `mqtt://100.162.5.201`).

    ![](./assets/configuracao.png)

4.  **Compile e Grave:**

    * Pronto, agora você pode fazer build da aplicação clicando no ícone de 'Build, Flash & Monitor' (que parece um raio ou uma chama) no menu bar

    * Quando o build terminar, ele vai pedir pra escolher entre *JTAG*, *UART* e *DFU*, escolha o UART e espere.

    * Quando o projeto estiver gravado na placa, será possivel ver o status da lixeira através do Monitor que abrirá.

    ![](./assets/funcionando.png)

    

*Autora: Samara Porto*