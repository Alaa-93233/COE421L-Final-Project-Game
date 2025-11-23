import jssc.SerialPort;
import jssc.SerialPortEvent;
import jssc.SerialPortEventListener;
import jssc.SerialPortException;
import jssc.SerialPortList;
import javax.swing.*;
import javax.swing.border.TitledBorder;
import java.awt.*;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
public class GameHQ extends JFrame {
   // SERIAL
   private JComboBox<String> portList;
   private JButton connectButton;
   private JLabel statusLabel;
   private SerialPort serialPort;
   private volatile boolean connected = false;
   private StringBuilder serialBuffer = new StringBuilder();
   // LIVE STATUS
   private JLabel currentGameLabel;
   private JLabel difficultyLabel;
   private JLabel roundLabel;
   private JLabel resultLabel;
   // VIRTUAL LEDs
   private JPanel[] ledPanels = new JPanel[3];
   // BUZZER
   private JPanel buzzerPanel;
   // TIMELINE
   private DefaultListModel<String> timelineModel;
   private JList<String> timelineList;
   // STATS
   private JLabel avgRTLabel;
   private JLabel fastestRTLabel;
   private JLabel accuracyLabel;
   private JLabel hardestLevelLabel;
   private JProgressBar reactionMeter;
   // STATS DATA
   private java.util.List<Long> reactionTimes = new ArrayList<>();
   private long fastestRT = Long.MAX_VALUE;
   private int totalInputs = 0;
   private int correctInputs = 0;
   private int hardestLevel = 0;
   private int lastGame = 0;
   private int lastDiff = 0;
   private int lastTotalRounds = 0;
   private boolean lastResultWin = false;
   public GameHQ() {
       super("Game HQ – Java Control & Monitoring");
       setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
       setSize(900, 600);
       setLocationRelativeTo(null);
       setLayout(new BorderLayout());
       initUI();
       refreshPorts();
   }
   // ============================================================
   // UI SETUP
   // ============================================================
   private void initUI() {
       // TOP BAR
       JPanel topPanel = new JPanel(new FlowLayout(FlowLayout.LEFT));
       portList = new JComboBox<>();
       connectButton = new JButton("Connect");
       statusLabel = new JLabel("Disconnected");
       statusLabel.setForeground(Color.RED);
       topPanel.add(new JLabel("Serial Port:"));
       topPanel.add(portList);
       topPanel.add(connectButton);
       topPanel.add(statusLabel);
       add(topPanel, BorderLayout.NORTH);
       // CENTER LAYOUT
       JPanel centerPanel = new JPanel(new GridLayout(1, 2));
       // LEFT PANEL
       JPanel leftPanel = new JPanel();
       leftPanel.setLayout(new BoxLayout(leftPanel, BoxLayout.Y_AXIS));
       // STATUS BOX
       JPanel statusBox = new JPanel(new GridLayout(4, 1));
       statusBox.setBorder(new TitledBorder("Live Status"));
       currentGameLabel = new JLabel("Game: -");
       difficultyLabel = new JLabel("Difficulty: -");
       roundLabel = new JLabel("Round: -");
       resultLabel = new JLabel("Result: -");
       statusBox.add(currentGameLabel);
       statusBox.add(difficultyLabel);
       statusBox.add(roundLabel);
       statusBox.add(resultLabel);
       // LED BOX
       JPanel ledBox = new JPanel(new GridLayout(1, 3));
       ledBox.setBorder(new TitledBorder("Virtual LEDs"));
       for (int i = 0; i < 3; i++) {
           JPanel p = new JPanel();
           p.setBackground(Color.DARK_GRAY);
           p.setPreferredSize(new Dimension(40, 40));
           ledPanels[i] = p;
           ledBox.add(p);
       }
       // BUZZER
       JPanel buzzerBox = new JPanel(new BorderLayout());
       buzzerBox.setBorder(new TitledBorder("Virtual Buzzer"));
       buzzerPanel = new JPanel();
       buzzerPanel.setBackground(Color.GRAY);
       buzzerPanel.setPreferredSize(new Dimension(40, 40));
       buzzerBox.add(buzzerPanel, BorderLayout.CENTER);
       // STATS
       JPanel statsBox = new JPanel(new GridLayout(5, 1));
       statsBox.setBorder(new TitledBorder("Stats"));
       avgRTLabel = new JLabel("Avg RT: - ms");
       fastestRTLabel = new JLabel("Fastest RT: - ms");
       accuracyLabel = new JLabel("Accuracy: - %");
       hardestLevelLabel = new JLabel("Hardest level: -");
       reactionMeter = new JProgressBar(0, 2000);
       reactionMeter.setStringPainted(true);
       reactionMeter.setString("Reaction Time");
       statsBox.add(avgRTLabel);
       statsBox.add(fastestRTLabel);
       statsBox.add(accuracyLabel);
       statsBox.add(hardestLevelLabel);
       statsBox.add(reactionMeter);
       leftPanel.add(statusBox);
       leftPanel.add(Box.createVerticalStrut(10));
       leftPanel.add(ledBox);
       leftPanel.add(Box.createVerticalStrut(10));
       leftPanel.add(buzzerBox);
       leftPanel.add(Box.createVerticalStrut(10));
       leftPanel.add(statsBox);
       // RIGHT PANEL – TIMELINE
       JPanel rightPanel = new JPanel(new BorderLayout());
       rightPanel.setBorder(new TitledBorder("Timeline"));
       timelineModel = new DefaultListModel<>();
       timelineList = new JList<>(timelineModel);
       JScrollPane scroll = new JScrollPane(timelineList);
       rightPanel.add(scroll, BorderLayout.CENTER);
       centerPanel.add(leftPanel);
       centerPanel.add(rightPanel);
       add(centerPanel, BorderLayout.CENTER);
       // BOTTOM PANEL BUTTONS
       JPanel bottomPanel = new JPanel(new FlowLayout(FlowLayout.LEFT));
       JButton sendStart = new JButton("Send CMD START");
       JButton sendReset = new JButton("Send CMD RESET");
       bottomPanel.add(sendStart);
       bottomPanel.add(sendReset);
       add(bottomPanel, BorderLayout.SOUTH);
       connectButton.addActionListener(e -> {
           if (!connected) connect();
           else disconnect();
       });
       sendStart.addActionListener(e -> writeToArduino("CMD START"));
       sendReset.addActionListener(e -> writeToArduino("CMD RESET"));
   }
   // ============================================================
   // SERIAL PORT MANAGEMENT (JSSC)
   // ============================================================
   private void refreshPorts() {
       portList.removeAllItems();
       String[] ports = SerialPortList.getPortNames();
       if (ports.length == 0) {
           portList.addItem("No Ports Found");
           return;
       }
       for (String p : ports) portList.addItem(p);
   }
   private void connect() {
       String sel = (String) portList.getSelectedItem();
       if (sel == null || sel.startsWith("No")) return;
       serialPort = new SerialPort(sel);
       try {
           serialPort.openPort();
           serialPort.setParams(
                   SerialPort.BAUDRATE_9600,
                   SerialPort.DATABITS_8,
                   SerialPort.STOPBITS_1,
                   SerialPort.PARITY_NONE
           );
           serialPort.addEventListener(new SerialPortEventListener() {
               @Override
               public void serialEvent(SerialPortEvent e) {
                   if (e.isRXCHAR()) readSerial();
               }
           });
           connected = true;
           connectButton.setText("Disconnect");
           statusLabel.setText("Connected");
           statusLabel.setForeground(Color.GREEN);
           appendTimeline("Connected to " + sel);
       } catch (SerialPortException ex) {
           appendTimeline("Connect error: " + ex.getMessage());
       }
   }
   private void disconnect() {
       if (!connected) return;
       try {
           serialPort.closePort();
       } catch (SerialPortException ignored) {}
       connected = false;
       connectButton.setText("Connect");
       statusLabel.setText("Disconnected");
       statusLabel.setForeground(Color.RED);
       appendTimeline("Disconnected.");
   }
   private void readSerial() {
       try {
           String data = serialPort.readString();
           if (data == null) return;
           serialBuffer.append(data);
           int idx;
           while ((idx = serialBuffer.indexOf("\n")) != -1) {
               String line = serialBuffer.substring(0, idx).trim();
               serialBuffer.delete(0, idx + 1);
               SwingUtilities.invokeLater(() -> handleSerialLine(line));
           }
       } catch (SerialPortException ignored) {}
   }
   private void writeToArduino(String s) {
       if (!connected) {
           appendTimeline("PC (not connected): " + s);
           return;
       }
       try {
           serialPort.writeString(s + "\n");
           appendTimeline("PC→ " + s);
       } catch (SerialPortException ex) {
           appendTimeline("Write error: " + ex.getMessage());
       }
   }
   // ============================================================
   // PROTOCOL HANDLING
   // ============================================================
   private void handleSerialLine(String line) {
       appendTimeline("ARD: " + line);
       try {
           if (line.startsWith("GAME:")) {
               int g = Integer.parseInt(line.substring(5).trim());
               lastGame = g;
               currentGameLabel.setText("Game: " + g);
           } else if (line.startsWith("DIFF:")) {
               int d = Integer.parseInt(line.substring(5).trim());
               lastDiff = d;
               difficultyLabel.setText("Difficulty: " + d);
               hardestLevel = Math.max(hardestLevel, d);
           } else if (line.startsWith("ROUND:")) {
               int r = Integer.parseInt(line.substring(6).trim());
               lastTotalRounds = r;
               roundLabel.setText("Round: " + r);
           } else if (line.startsWith("LED:")) {
               int idx = Integer.parseInt(line.substring(4).trim());
               updateVirtualLEDs(idx);
           } else if (line.startsWith("BTN:")) {
               int idx = Integer.parseInt(line.substring(4).trim());
               flashVirtualLED(idx);
           } else if (line.startsWith("BUZZER:")) {
               String v = line.substring(7).trim();
               buzzerPanel.setBackground(v.equals("ON") ? Color.ORANGE : Color.GRAY);
           } else if (line.startsWith("RT:")) {
               long ms = Long.parseLong(line.substring(3).trim());
               handleReaction(ms);
           } else if (line.startsWith("RESULT:")) {
               String res = line.substring(7).trim();
               lastResultWin = res.equals("WIN");
               resultLabel.setText("Result: " + res);
               reactionTimes.clear();
               fastestRT = Long.MAX_VALUE;
               totalInputs = 0;
               correctInputs = 0;
               reactionMeter.setValue(0);
               reactionMeter.setString("Reaction Time");
           }
       } catch (Exception ex) {
           appendTimeline("Error parsing: " + ex.getMessage());
       }
   }
   private void handleReaction(long ms) {
       int val = (int) Math.min(ms, 2000);
       reactionMeter.setValue(val);
       reactionMeter.setString(ms + " ms");
       totalInputs++;
       if (ms >= 0) {
           reactionTimes.add(ms);
           fastestRT = Math.min(fastestRT, ms);
           correctInputs++;
       }
       updateStatsLabels();
   }
   // ============================================================
   // GUI HELPERS
   // ============================================================
   private void updateVirtualLEDs(int idx) {
       if (idx == -1) {
           for (JPanel p : ledPanels) p.setBackground(Color.DARK_GRAY);
           return;
       }
       for (int i = 0; i < 3; i++) {
           if (i == idx) {
               if (i == 0) ledPanels[i].setBackground(Color.RED);
               else if (i == 1) ledPanels[i].setBackground(Color.GREEN);
               else ledPanels[i].setBackground(Color.BLUE);
           } else {
               ledPanels[i].setBackground(Color.DARK_GRAY);
           }
       }
   }
   private void flashVirtualLED(int idx) {
       if (idx < 0 || idx > 2) return;
       Color c;
       if (idx == 0) c = Color.RED;
       else if (idx == 1) c = Color.GREEN;
       else c = Color.BLUE;
       ledPanels[idx].setBackground(c);
       Timer t = new Timer(150, e -> ledPanels[idx].setBackground(Color.DARK_GRAY));
       t.setRepeats(false);
       t.start();
   }
   private void appendTimeline(String msg) {
       String time = new SimpleDateFormat("HH:mm:ss").format(new Date());
       timelineModel.addElement("[" + time + "] " + msg);
       timelineList.ensureIndexIsVisible(timelineModel.size() - 1);
   }
   private void updateStatsLabels() {
       if (reactionTimes.isEmpty()) {
           avgRTLabel.setText("Avg RT: - ms");
           fastestRTLabel.setText("Fastest RT: - ms");
       } else {
           long sum = 0;
           for (Long v : reactionTimes) sum += v;
           long avg = sum / reactionTimes.size();
           avgRTLabel.setText("Avg RT: " + avg + " ms");
           fastestRTLabel.setText("Fastest RT: " + fastestRT + " ms");
       }
       if (totalInputs == 0) {
           accuracyLabel.setText("Accuracy: - %");
       } else {
           double acc = (correctInputs * 100.0) / totalInputs;
           accuracyLabel.setText(String.format("Accuracy: %.1f %%", acc));
       }
       hardestLevelLabel.setText("Hardest level: " + hardestLevel);
   }
   // ============================================================
   // MAIN
   // ============================================================
   public static void main(String[] args) {
       SwingUtilities.invokeLater(() -> new GameHQ().setVisible(true));
   }
}
