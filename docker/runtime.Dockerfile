FROM debian:13-slim

WORKDIR /opt/cymra

COPY builds/linux/release/cymra ./cymra-release
COPY builds/linux/debug/cymra ./cymra-debug

RUN chmod +x ./cymra-release
RUN chmod +x ./cymra-debug

# HTTP-Port
EXPOSE 80

ENTRYPOINT ["./cymra-release"]