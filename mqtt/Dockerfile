FROM eclipse-mosquitto:2.0

# Create dirs with correct permissions
RUN mkdir -p /mosquitto/data /mosquitto/log && \
    chown -R mosquitto:mosquitto /mosquitto

EXPOSE 1883 9001

USER mosquitto

CMD ["mosquitto", "-c", "/mosquitto/config/mosquitto.conf"]
