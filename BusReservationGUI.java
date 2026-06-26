import javax.swing.*;
import java.awt.*;
import java.awt.event.*;
import java.io.*;
import java.nio.file.*;

/*
 * HOW TO USE:
 * 1. Compile C++:   g++ -std=c++17 -o BusSystem "BUS reservation system.cpp"
 * 2. Compile Java:  javac BusReservationGUI.java
 * 3. Run:           java BusReservationGUI
 *
 * IMPORTANT: Set CPP_EXECUTABLE below to your compiled C++ binary name.
 *   Windows: "BusSystem.exe"
 *   Linux:   "./BusSystem"
 */

public class BusReservationGUI extends JFrame {

    // ── Change this to your C++ binary name ──────────────────────────
    static final String CPP_EXECUTABLE = "BUS.exe";

    // ── Output area (shared across all buttons) ───────────────────────
    JTextArea outputArea;

    // ── Input fields ──────────────────────────────────────────────────
    JTextField passengerIDField, busNumberField, dateField;
    JTextField cancelPIDField, cancelRIDField;
    JTextField regNameField, regPhoneField;
    JComboBox<String> regGenderBox;
    JTextField addBusNumField, addRouteField, addCapField, addFareField;

    public BusReservationGUI() {
        setTitle("Bus Reservation System");
        setSize(750, 600);
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setLocationRelativeTo(null);

        // ── Main layout: left panel + right output ────────────────────
        JSplitPane split = new JSplitPane(JSplitPane.HORIZONTAL_SPLIT);
        split.setDividerLocation(310);

        // Left side — tabbed panels
        JTabbedPane tabs = new JTabbedPane();
        tabs.addTab("View",     buildViewTab());
        tabs.addTab("Book",     buildBookTab());
        tabs.addTab("Cancel",   buildCancelTab());
        tabs.addTab("Register", buildRegisterTab());
        tabs.addTab("Add Bus",  buildAddBusTab());
        split.setLeftComponent(tabs);

        // Right side — output box
        outputArea = new JTextArea();
        outputArea.setEditable(false);
        outputArea.setFont(new Font("Monospaced", Font.PLAIN, 12));
        outputArea.setLineWrap(true);
        outputArea.setWrapStyleWord(true);
        outputArea.setText("Output will appear here...");
        JScrollPane scroll = new JScrollPane(outputArea);
        scroll.setBorder(BorderFactory.createTitledBorder("Output"));
        split.setRightComponent(scroll);

        add(split);
        setVisible(true);
    }

    // ════════════════════════════════════════
    //  TAB 1 — VIEW  (Buses / Passengers)
    // ════════════════════════════════════════
    JPanel buildViewTab() {
        JPanel p = new JPanel();
        p.setLayout(new BoxLayout(p, BoxLayout.Y_AXIS));
        p.setBorder(BorderFactory.createEmptyBorder(15, 15, 15, 15));

        p.add(new JLabel("Click to view data:"));
        p.add(Box.createVerticalStrut(10));

        JButton listBuses = new JButton("List All Buses");
        JButton listPassengers = new JButton("List All Passengers");
        JButton stats = new JButton("System Statistics");
        JButton save = new JButton("Save Data");

        // Make buttons same width
        Dimension btnSize = new Dimension(200, 35);
        for (JButton b : new JButton[]{listBuses, listPassengers, stats, save}) {
            b.setMaximumSize(btnSize);
            b.setAlignmentX(Component.LEFT_ALIGNMENT);
            p.add(b);
            p.add(Box.createVerticalStrut(8));
        }

        // ── Also: view seat map for a bus ──
        p.add(Box.createVerticalStrut(10));
        p.add(new JLabel("Seat map for bus number:"));
        JTextField seatMapBus = new JTextField(10);
        seatMapBus.setMaximumSize(new Dimension(200, 30));
        seatMapBus.setAlignmentX(Component.LEFT_ALIGNMENT);
        p.add(seatMapBus);
        p.add(Box.createVerticalStrut(5));
        JButton seatMapBtn = new JButton("View Seat Map");
        seatMapBtn.setMaximumSize(btnSize);
        seatMapBtn.setAlignmentX(Component.LEFT_ALIGNMENT);
        p.add(seatMapBtn);

        // ── Also: view bookings for a passenger ──
        p.add(Box.createVerticalStrut(10));
        p.add(new JLabel("Bookings for passenger ID:"));
        JTextField bookingPID = new JTextField(10);
        bookingPID.setMaximumSize(new Dimension(200, 30));
        bookingPID.setAlignmentX(Component.LEFT_ALIGNMENT);
        p.add(bookingPID);
        p.add(Box.createVerticalStrut(5));
        JButton bookingsBtn = new JButton("View My Bookings");
        bookingsBtn.setMaximumSize(btnSize);
        bookingsBtn.setAlignmentX(Component.LEFT_ALIGNMENT);
        p.add(bookingsBtn);

        // ── Button actions ──
        listBuses.addActionListener(e -> showOutput(sendToBackend("LIST_BUSES")));
        listPassengers.addActionListener(e -> showOutput(sendToBackend("LIST_PASSENGERS")));
        stats.addActionListener(e -> showOutput(sendToBackend("GET_STATS")));
        save.addActionListener(e -> showOutput(sendToBackend("SAVE_DATA")));
        seatMapBtn.addActionListener(e -> {
            String bus = seatMapBus.getText().trim();
            if (bus.isEmpty()) { showOutput("Please enter a bus number."); return; }
            showOutput(sendToBackend("SEAT_MAP|" + bus));
        });
        bookingsBtn.addActionListener(e -> {
            String pid = bookingPID.getText().trim();
            if (pid.isEmpty()) { showOutput("Please enter a passenger ID."); return; }
            showOutput(sendToBackend("GET_BOOKINGS|" + pid));
        });

        return p;
    }

    // ════════════════════════════════════════
    //  TAB 2 — BOOK TICKET
    // ════════════════════════════════════════
    JPanel buildBookTab() {
        JPanel p = new JPanel(new GridLayout(0, 2, 8, 8));
        p.setBorder(BorderFactory.createEmptyBorder(15, 15, 15, 15));

        p.add(new JLabel("Passenger ID:"));
        passengerIDField = new JTextField();
        p.add(passengerIDField);

        p.add(new JLabel("Bus Number:"));
        busNumberField = new JTextField();
        p.add(busNumberField);

        p.add(new JLabel("Date (DD/MM/YYYY):"));
        dateField = new JTextField("01/01/2025");
        p.add(dateField);

        p.add(new JLabel(""));  // spacer
        JButton bookBtn = new JButton("Book Ticket");
        bookBtn.addActionListener(e -> bookTicket());
        p.add(bookBtn);

        return p;
    }

    // ════════════════════════════════════════
    //  TAB 3 — CANCEL TICKET
    // ════════════════════════════════════════
    JPanel buildCancelTab() {
        JPanel p = new JPanel(new GridLayout(0, 2, 8, 8));
        p.setBorder(BorderFactory.createEmptyBorder(15, 15, 15, 15));

        p.add(new JLabel("Passenger ID:"));
        cancelPIDField = new JTextField();
        p.add(cancelPIDField);

        p.add(new JLabel("Reservation ID:"));
        cancelRIDField = new JTextField();
        p.add(cancelRIDField);

        p.add(new JLabel(""));
        JButton cancelBtn = new JButton("Cancel Reservation");
        cancelBtn.addActionListener(e -> cancelTicket());
        p.add(cancelBtn);

        return p;
    }

    // ════════════════════════════════════════
    //  TAB 4 — REGISTER PASSENGER
    // ════════════════════════════════════════
    JPanel buildRegisterTab() {
        JPanel p = new JPanel(new GridLayout(0, 2, 8, 8));
        p.setBorder(BorderFactory.createEmptyBorder(15, 15, 15, 15));

        p.add(new JLabel("Full Name:"));
        regNameField = new JTextField();
        p.add(regNameField);

        p.add(new JLabel("Phone Number:"));
        regPhoneField = new JTextField();
        p.add(regPhoneField);

        p.add(new JLabel("Gender:"));
        regGenderBox = new JComboBox<>(new String[]{"Male", "Female"});
        p.add(regGenderBox);

        p.add(new JLabel(""));
        JButton regBtn = new JButton("Register");
        regBtn.addActionListener(e -> registerPassenger());
        p.add(regBtn);

        return p;
    }

    // ════════════════════════════════════════
    //  TAB 5 — ADD BUS
    // ════════════════════════════════════════
    JPanel buildAddBusTab() {
        JPanel p = new JPanel(new GridLayout(0, 2, 8, 8));
        p.setBorder(BorderFactory.createEmptyBorder(15, 15, 15, 15));

        p.add(new JLabel("Bus Number:"));
        addBusNumField = new JTextField();
        p.add(addBusNumField);

        p.add(new JLabel("Route (e.g. KHI-LHR):"));
        addRouteField = new JTextField();
        p.add(addRouteField);

        p.add(new JLabel("Capacity (seats):"));
        addCapField = new JTextField();
        p.add(addCapField);

        p.add(new JLabel("Base Fare (PKR):"));
        addFareField = new JTextField();
        p.add(addFareField);

        p.add(new JLabel(""));
        JButton addBtn = new JButton("Add Bus");
        addBtn.addActionListener(e -> addBus());
        p.add(addBtn);

        return p;
    }

    // ════════════════════════════════════════
    //  ACTIONS
    // ════════════════════════════════════════

    void bookTicket() {
        String pid  = passengerIDField.getText().trim();
        String bus  = busNumberField.getText().trim();
        String date = dateField.getText().trim();
        if (pid.isEmpty() || bus.isEmpty() || date.isEmpty()) {
            showOutput("Please fill all fields.");
            return;
        }
        showOutput(sendToBackend("BOOK_TICKET|" + pid + "|" + bus + "|" + date));
    }

    void cancelTicket() {
        String pid = cancelPIDField.getText().trim();
        String rid = cancelRIDField.getText().trim();
        if (pid.isEmpty() || rid.isEmpty()) {
            showOutput("Please fill all fields.");
            return;
        }
        int confirm = JOptionPane.showConfirmDialog(this,
            "Cancel reservation #" + rid + "?", "Confirm", JOptionPane.YES_NO_OPTION);
        if (confirm == JOptionPane.YES_OPTION) {
            showOutput(sendToBackend("CANCEL_TICKET|" + pid + "|" + rid));
        }
    }

    void registerPassenger() {
        String name   = regNameField.getText().trim();
        String phone  = regPhoneField.getText().trim();
        String gender = regGenderBox.getSelectedIndex() == 0 ? "1" : "2";
        if (name.isEmpty() || phone.isEmpty()) {
            showOutput("Please fill all fields.");
            return;
        }
        showOutput(sendToBackend("REGISTER_PASSENGER|" + name + "|" + phone + "|" + gender));
    }

    void addBus() {
        String busNum = addBusNumField.getText().trim();
        String route  = addRouteField.getText().trim();
        String cap    = addCapField.getText().trim();
        String fare   = addFareField.getText().trim();
        if (busNum.isEmpty() || route.isEmpty() || cap.isEmpty() || fare.isEmpty()) {
            showOutput("Please fill all fields.");
            return;
        }
        showOutput(sendToBackend("ADD_BUS|1|" + busNum + "|" + route + "|" + cap + "|" + fare));
    }

    // ════════════════════════════════════════
    //  BACKEND COMMUNICATION
    //  Write to request.txt → run C++ cmd → read response.txt
    // ════════════════════════════════════════

    String sendToBackend(String command) {
        try {
            // 1. Write command
            Files.writeString(Path.of("request.txt"), command + "\n");

            // 2. Run C++ binary in command mode
            ProcessBuilder pb = new ProcessBuilder(CPP_EXECUTABLE, "cmd");
            pb.redirectErrorStream(true);
            pb.directory(new File("."));
            Process proc = pb.start();
            proc.getInputStream().readAllBytes(); // drain output
            proc.waitFor();

            // 3. Read response
            File f = new File("response.txt");
            if (!f.exists()) return "No response from backend.";
            return Files.readString(Path.of("response.txt")).trim();

        } catch (IOException ex) {
            return "ERROR: Cannot launch C++ backend.\n"
                 + "Make sure '" + CPP_EXECUTABLE + "' is in the same folder.\n"
                 + "Details: " + ex.getMessage();
        } catch (InterruptedException ex) {
            Thread.currentThread().interrupt();
            return "ERROR: Interrupted.";
        }
    }

    void showOutput(String text) {
        outputArea.setText(text);
        outputArea.setCaretPosition(0);
    }

    // ════════════════════════════════════════
    //  MAIN
    // ════════════════════════════════════════

    public static void main(String[] args) {
        SwingUtilities.invokeLater(BusReservationGUI::new);
    }
}
